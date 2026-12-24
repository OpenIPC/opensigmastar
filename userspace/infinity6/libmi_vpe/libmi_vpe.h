/*
 * Types, prototypes and globals of libmi_vpe.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_VPE_H
#define LIBMI_VPE_H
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

struct MI_VPE_ChannelAttr_s;
struct MI_SYS_WindowRect_s;
struct MI_VPE_ChannelPara_s;
struct MI_VPE_RegionInfo_s;
struct MI_VPE_IspApiHeader_s;
struct MI_VPE_PortMode_s;
struct AllocIspData_s;
struct CreateChannel_s;
struct MI_VPE_IspInitPara_s;
struct MI_ISP_API_USERSPACE3A_ATTR_s;
struct DisablePort_s;
struct EnablePort_s;
struct FreeIspData_s;
struct GetChannelAttr_s;
struct GetChannelCrop_s;
struct GetChannelParam_s;
struct MI_VPE_PqParam_s;
struct GetChannelRegionLuma_s;
struct GetChannelRotation_s;
struct IspApiData_s;
struct GetPortCrop_s;
struct GetPortMode_s;
struct PortPosition_s;
struct SetChannelAttr_s;
struct SetChannelCrop_s;
struct SetChannelParam_s;
struct SetChannelRotation_s;
struct SetPortCrop_s;
struct SetPortMode_s;
struct SkipFrame_s;

typedef unsigned int MI_U32;
typedef int MI_S32;
typedef MI_U32 MI_VPE_CHANNEL;
typedef struct MI_VPE_ChannelAttr_s MI_VPE_ChannelAttr_t;
typedef MI_U32 MI_VPE_PORT;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_VPE_ChannelPara_s MI_VPE_ChannelPara_t;
typedef struct MI_VPE_RegionInfo_s MI_VPE_RegionInfo_t;
typedef enum {
	E_MI_SYS_ROTATE_NONE = 0,
	E_MI_SYS_ROTATE_90 = 1,
	E_MI_SYS_ROTATE_180 = 2,
	E_MI_SYS_ROTATE_270 = 3,
	E_MI_SYS_ROTATE_NUM = 4,
} MI_SYS_Rotate_e;
typedef struct MI_VPE_IspApiHeader_s MI_VPE_IspApiHeader_t;
typedef struct MI_VPE_PortMode_s MI_VPE_PortMode_t;
typedef struct AllocIspData_s MI_VPE_AllocIspData_t;
struct AllocIspData_s {
	MI_U32 u32Size;
	void *pUserVirAddr;
};
typedef struct CreateChannel_s MI_VPE_CreateChannel_t;
typedef unsigned short MI_U16;
typedef enum {
	E_MI_SYS_PIXEL_FRAME_YUV422_YUYV = 0,
	E_MI_SYS_PIXEL_FRAME_ARGB8888 = 1,
	E_MI_SYS_PIXEL_FRAME_ABGR8888 = 2,
	E_MI_SYS_PIXEL_FRAME_BGRA8888 = 3,
	E_MI_SYS_PIXEL_FRAME_RGB565 = 4,
	E_MI_SYS_PIXEL_FRAME_ARGB1555 = 5,
	E_MI_SYS_PIXEL_FRAME_ARGB4444 = 6,
	E_MI_SYS_PIXEL_FRAME_I2 = 7,
	E_MI_SYS_PIXEL_FRAME_I4 = 8,
	E_MI_SYS_PIXEL_FRAME_I8 = 9,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 10,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 = 12,
	E_MI_SYS_PIXEL_FRAME_YUV_MST_420 = 13,
	E_MI_SYS_PIXEL_FRAME_YUV422_UYVY = 14,
	E_MI_SYS_PIXEL_FRAME_YUV422_YVYU = 15,
	E_MI_SYS_PIXEL_FRAME_YUV422_VYUY = 16,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264 = 17,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265 = 18,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265 = 19,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE = 20,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM = 79,
	E_MI_SYS_PIXEL_FRAME_RGB888 = 80,
	E_MI_SYS_PIXEL_FRAME_BGR888 = 81,
	E_MI_SYS_PIXEL_FRAME_FORMAT_MAX = 82,
} MI_SYS_PixelFormat_e;
typedef enum {
	E_MI_VPE_HDR_TYPE_OFF = 0,
	E_MI_VPE_HDR_TYPE_VC = 1,
	E_MI_VPE_HDR_TYPE_DOL = 2,
	E_MI_VPE_HDR_TYPE_EMBEDDED = 3,
	E_MI_VPE_HDR_TYPE_LI = 4,
	E_MI_VPE_HDR_TYPE_MAX = 5,
} MI_VPE_HDRType_e;
typedef enum {
	E_MI_VPE_SENSOR_INVALID = 0,
	E_MI_VPE_SENSOR0 = 1,
	E_MI_VPE_SENSOR1 = 2,
	E_MI_VPE_SENSOR2 = 3,
	E_MI_VPE_SENSOR3 = 4,
	E_MI_VPE_SENSOR_MAX = 5,
} MI_VPE_SensorChannel_e;
typedef unsigned char MI_BOOL;
typedef enum {
	E_MI_VPE_RUN_INVALID = 0,
	E_MI_VPE_RUN_DVR_MODE = 1,
	E_MI_VPE_RUN_CAM_TOP_MODE = 2,
	E_MI_VPE_RUN_CAM_BOTTOM_MODE = 4,
	E_MI_VPE_RUN_CAM_MODE = 6,
	E_MI_VPE_RUN_REALTIME_TOP_MODE = 8,
	E_MI_VPE_RUN_REALTIME_BOTTOM_MODE = 16,
	E_MI_VPE_RUN_REALTIME_MODE = 24,
	E_MI_VPE_RUNNING_MODE_MAX = 25,
} MI_VPE_RunningMode_e;
typedef struct MI_VPE_IspInitPara_s MI_VPE_IspInitPara_t;
typedef unsigned char MI_U8;
struct MI_VPE_IspInitPara_s {
	MI_U32 u32Revision;
	MI_U32 u32Size;
	MI_U8 u8Data[64];
};
struct MI_VPE_ChannelAttr_s {
	MI_U16 u16MaxW;
	MI_U16 u16MaxH;
	MI_SYS_PixelFormat_e ePixFmt;
	MI_VPE_HDRType_e eHDRType;
	MI_VPE_SensorChannel_e eSensorBindId;
	MI_BOOL bNrEn;
	MI_BOOL bEdgeEn;
	MI_BOOL bEsEn;
	MI_BOOL bContrastEn;
	MI_BOOL bUvInvert;
	MI_BOOL bRotation;
	MI_VPE_RunningMode_e eRunningMode;
};
struct CreateChannel_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_ChannelAttr_t stVpeChAttr;
};
typedef struct MI_ISP_API_USERSPACE3A_ATTR_s MI_ISP_API_USERSPACE3A_ATTR_t;
struct MI_ISP_API_USERSPACE3A_ATTR_s {
	MI_SYS_PixelFormat_e ePixelFmt;
	MI_U32 eSensorBindId;
};
typedef struct DisablePort_s MI_VPE_DisablePort_t;
struct DisablePort_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
};
typedef struct EnablePort_s MI_VPE_EnablePort_t;
struct EnablePort_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
};
typedef struct FreeIspData_s MI_VPE_FreeIspData_t;
struct FreeIspData_s {
	void *pUserVirAddr;
};
typedef struct GetChannelAttr_s MI_VPE_GetChannelAttr_t;
struct GetChannelAttr_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_ChannelAttr_t stVpeChAttr;
};
typedef struct GetChannelCrop_s MI_VPE_GetChannelCrop_t;
struct MI_SYS_WindowRect_s {
	MI_U16 u16X;
	MI_U16 u16Y;
	MI_U16 u16Width;
	MI_U16 u16Height;
};
struct GetChannelCrop_s {
	MI_VPE_CHANNEL VpeCh;
	MI_SYS_WindowRect_t stCropInfo;
};
typedef struct GetChannelParam_s MI_VPE_GetChannelParam_t;
typedef struct MI_VPE_PqParam_s MI_VPE_PqParam_t;
struct MI_VPE_PqParam_s {
	MI_U8 u8NrcSfStr;
	MI_U8 u8NrcTfStr;
	MI_U8 u8NrySfStr;
	MI_U8 u8NryTfStr;
	MI_U8 u8NryBlendMotionTh;
	MI_U8 u8NryBlendStillTh;
	MI_U8 u8NryBlendMotionWei;
	MI_U8 u8NryBlendOtherWei;
	MI_U8 u8NryBlendStillWei;
	MI_U8 u8EdgeGain[6];
	MI_U8 u8Contrast;
};
typedef enum {
	E_MI_VPE_3DNR_LEVEL_OFF = 0,
	E_MI_VPE_3DNR_LEVEL1 = 1,
	E_MI_VPE_3DNR_LEVEL2 = 2,
	E_MI_VPE_3DNR_LEVEL3 = 3,
	E_MI_VPE_3DNR_LEVEL4 = 4,
	E_MI_VPE_3DNR_LEVEL5 = 5,
	E_MI_VPE_3DNR_LEVEL6 = 6,
	E_MI_VPE_3DNR_LEVEL7 = 7,
	E_MI_VPE_3DNR_LEVEL_NUM = 8,
} MI_VPE_3DNR_Level_e;
struct MI_VPE_ChannelPara_s {
	MI_VPE_PqParam_t stPqParam;
	MI_VPE_HDRType_e eHDRType;
	MI_VPE_3DNR_Level_e e3DNRLevel;
	MI_BOOL bMirror;
	MI_BOOL bFlip;
	MI_BOOL bWdrEn;
	MI_BOOL bEnLdc;
};
struct GetChannelParam_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_ChannelPara_t stVpeParam;
};
typedef struct GetChannelRegionLuma_s MI_VPE_GetChannelRegionLuma_t;
struct GetChannelRegionLuma_s {
	MI_VPE_CHANNEL VpeCh;
	MI_SYS_WindowRect_t astWinRect[6];
	MI_U32 u32RegionNum;
	MI_U32 au32LumaData[6];
	MI_S32 s32MilliSec;
};
typedef struct GetChannelRotation_s MI_VPE_GetChannelRotation_t;
struct GetChannelRotation_s {
	MI_VPE_CHANNEL VpeCh;
	MI_SYS_Rotate_e Type;
};
typedef struct IspApiData_s MI_VPE_IspApiData_t;
struct MI_VPE_IspApiHeader_s {
	MI_U32 u32HeadSize;
	MI_U32 u32DataLen;
	MI_U32 u32CtrlID;
	MI_U32 u32Channel;
	MI_S32 s32Ret;
};
struct IspApiData_s {
	MI_VPE_IspApiHeader_t stIspApiDataHeader;
	void *pVirData;
};
typedef struct GetPortCrop_s MI_VPE_GetPortCrop_t;
struct GetPortCrop_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
	MI_SYS_WindowRect_t stOutCropInfo;
};
typedef struct GetPortMode_s MI_VPE_GetPortMode_t;
typedef enum {
	E_MI_SYS_COMPRESS_MODE_NONE = 0,
	E_MI_SYS_COMPRESS_MODE_SEG = 1,
	E_MI_SYS_COMPRESS_MODE_LINE = 2,
	E_MI_SYS_COMPRESS_MODE_FRAME = 3,
	E_MI_SYS_COMPRESS_MODE_BUTT = 4,
} MI_SYS_CompressMode_e;
struct MI_VPE_PortMode_s {
	MI_U16 u16Width;
	MI_U16 u16Height;
	MI_BOOL bMirror;
	MI_BOOL bFlip;
	MI_SYS_PixelFormat_e ePixelFormat;
	MI_SYS_CompressMode_e eCompressMode;
};
struct GetPortMode_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
	MI_VPE_PortMode_t stVpeMode;
};
typedef struct PortPosition_s MI_VPE_PortPosition_t;
struct PortPosition_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
	MI_SYS_WindowRect_t stPortPositionInfo;
};
typedef struct SetChannelAttr_s MI_VPE_SetChannelAttr_t;
struct SetChannelAttr_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_ChannelAttr_t stVpeChAttr;
};
typedef struct SetChannelCrop_s MI_VPE_SetChannelCrop_t;
struct SetChannelCrop_s {
	MI_VPE_CHANNEL VpeCh;
	MI_SYS_WindowRect_t stCropInfo;
};
typedef struct SetChannelParam_s MI_VPE_SetChannelParam_t;
struct SetChannelParam_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_ChannelPara_t stVpeParam;
};
typedef struct SetChannelRotation_s MI_VPE_SetChannelRotation_t;
struct SetChannelRotation_s {
	MI_VPE_CHANNEL VpeCh;
	MI_SYS_Rotate_e eType;
};
typedef struct SetPortCrop_s MI_VPE_SetPortCrop_t;
struct SetPortCrop_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
	MI_SYS_WindowRect_t stOutCropInfo;
};
typedef struct SetPortMode_s MI_VPE_SetPortMode_t;
struct SetPortMode_s {
	MI_VPE_CHANNEL VpeCh;
	MI_VPE_PORT VpePort;
	MI_VPE_PortMode_t stVpeMode;
};
typedef struct SkipFrame_s MI_VPE_SkipFrame_t;
struct SkipFrame_s {
	MI_VPE_CHANNEL VpeCh;
	MI_U32 u32SkipFrameNum;
};
struct MI_VPE_RegionInfo_s {
	MI_SYS_WindowRect_t *pstWinRect;
	MI_U32 u32RegionNum;
};

extern MI_S32 MI_VPE_Alloc_IspDataBuf(MI_U32 u32Size, void **pUserVirAddr);
extern MI_S32 MI_VPE_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr);
extern MI_S32 MI_VPE_DestroyChannel(MI_VPE_CHANNEL VpeCh);
extern MI_S32 MI_VPE_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort);
extern MI_S32 MI_VPE_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort);
extern MI_S32 MI_VPE_Free_IspDataBuf(void *pUserBuf);
extern MI_S32 MI_VPE_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr);
extern MI_S32 MI_VPE_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo);
extern MI_S32 MI_VPE_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam);
extern MI_S32 MI_VPE_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec);
extern MI_S32 MI_VPE_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType);
extern MI_S32 MI_VPE_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData);
extern MI_S32 MI_VPE_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo);
extern MI_S32 MI_VPE_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);
extern MI_S32 MI_VPE_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo);
extern MI_S32 MI_VPE_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr);
extern MI_S32 MI_VPE_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo);
extern MI_S32 MI_VPE_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam);
extern MI_S32 MI_VPE_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType);
extern MI_S32 MI_VPE_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData);
extern MI_S32 MI_VPE_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo);
extern MI_S32 MI_VPE_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);
extern MI_S32 MI_VPE_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo);
extern MI_S32 MI_VPE_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum);
extern MI_S32 MI_VPE_StartChannel(MI_VPE_CHANNEL VpeCh);
extern MI_S32 MI_VPE_StopChannel(MI_VPE_CHANNEL VpeCh);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);

extern __attribute__((visibility("hidden"))) int midev_fd;
#endif
