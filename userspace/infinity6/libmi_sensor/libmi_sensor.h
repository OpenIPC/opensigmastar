/*
 * Types, prototypes and globals of libmi_sensor.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_SENSOR_H
#define LIBMI_SENSOR_H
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

struct MI_SNR_Res_s;
struct MI_SNR_PADInfo_s;
struct MI_SNR_PlaneInfo_s;
struct MI_SNR_CustFunc_s;
struct MI_SNR_Disable_s;
struct MI_SNR_Enable_s;
struct MI_SNR_GetBT656SrcType_s;
struct MI_SNR_GetCurRes_s;
struct MI_SYS_WindowRect_s;
struct MI_SYS_WindowSize_s;
struct MI_SNR_GetFps_s;
struct MI_SNR_GetOrien_s;
struct MI_SNR_GetPadInfo_s;
struct MI_SNR_AttrParallel_s;
struct MI_VIF_SyncAttr_s;
struct MI_SNR_MipiAttr_s;
struct MI_SNR_AttrBt656_s;
struct MI_SNR_GetPlaneInfo_s;
struct MI_SNR_GetPlaneMode_s;
struct MI_SNR_GetRes_s;
struct MI_SNR_QueryResCount_s;
struct MI_SNR_SetFps_s;
struct MI_SNR_SetOrien_s;
struct MI_SNR_SetPlaneMode_s;
struct MI_SNR_SetRes_s;

typedef enum {
	E_MI_SNR_PAD_ID_0 = 0,
	E_MI_SNR_PAD_ID_1 = 1,
	E_MI_SNR_PAD_ID_2 = 2,
	E_MI_SNR_PAD_ID_3 = 3,
	E_MI_SNR_PAD_ID_MAX = 3,
	E_MI_SNR_PAD_ID_NA = 255,
} MI_SNR_PAD_ID_e;
typedef unsigned int MI_U32;
typedef enum {
	E_MI_SNR_CUSTDATA_TO_DRIVER = 0,
	E_MI_SNR_CUSTDATA_TO_USER = 1,
	E_MI_SNR_CUSTDATA_MAX = 1,
} MI_SNR_CUST_DIR_e;
typedef int MI_S32;
typedef enum {
	E_MI_SNR_ANADEC_SRC_NO_READY = 0,
	E_MI_SNR_ANADEC_SRC_DISCNT = 1,
	E_MI_SNR_ANADEC_SRC_PAL = 2,
	E_MI_SNR_ANADEC_SRC_NTSC = 3,
	E_MI_SNR_ANADEC_SRC_HD_25P = 4,
	E_MI_SNR_ANADEC_SRC_HD_30P = 5,
	E_MI_SNR_ANADEC_SRC_HD_50P = 6,
	E_MI_SNR_ANADEC_SRC_HD_60P = 7,
	E_MI_SNR_ANADEC_SRC_FHD_25P = 8,
	E_MI_SNR_ANADEC_SRC_FHD_30P = 9,
	E_MI_SNR_ANADEC_SRC_NUM = 10,
} MI_SNR_Anadec_SrcType_e;
typedef unsigned char MI_U8;
typedef struct MI_SNR_Res_s MI_SNR_Res_t;
typedef unsigned char MI_BOOL;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SNR_CustFunc_s MI_SNR_CustFunc_t;
struct MI_SNR_CustFunc_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U32 u32CmdId;
	MI_U32 u32DataSize;
	void *pCustData;
	MI_SNR_CUST_DIR_e eDir;
};
typedef struct MI_SNR_Disable_s MI_SNR_Disable_t;
struct MI_SNR_Disable_s {
	MI_SNR_PAD_ID_e eSnrPadId;
};
typedef struct MI_SNR_Enable_s MI_SNR_Enable_t;
struct MI_SNR_Enable_s {
	MI_SNR_PAD_ID_e eSnrPadId;
};
typedef struct MI_SNR_GetBT656SrcType_s MI_SNR_GetBT656SrcType_t;
struct MI_SNR_GetBT656SrcType_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U32 u32PlaneId;
	MI_SNR_Anadec_SrcType_e stSrcType;
};
typedef struct MI_SNR_GetCurRes_s MI_SNR_GetCurRes_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef unsigned short MI_U16;
struct MI_SYS_WindowRect_s {
	MI_U16 u16X;
	MI_U16 u16Y;
	MI_U16 u16Width;
	MI_U16 u16Height;
};
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
struct MI_SYS_WindowSize_s {
	MI_U16 u16Width;
	MI_U16 u16Height;
};
typedef signed char MI_S8;
struct MI_SNR_Res_s {
	MI_SYS_WindowRect_t stCropRect;
	MI_SYS_WindowSize_t stOutputSize;
	MI_U32 u32MaxFps;
	MI_U32 u32MinFps;
	MI_S8 strResDesc[32];
};
struct MI_SNR_GetCurRes_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U8 u8ResIndex;
	MI_SNR_Res_t stSnrRes;
};
typedef struct MI_SNR_GetFps_s MI_SNR_GetFps_t;
struct MI_SNR_GetFps_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U32 u32Fps;
};
typedef struct MI_SNR_GetOrien_s MI_SNR_GetOrien_t;
struct MI_SNR_GetOrien_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_BOOL bMirror;
	MI_BOOL bFlip;
};
typedef struct MI_SNR_GetPadInfo_s MI_SNR_GetPadInfo_t;
typedef enum {
	E_MI_VIF_MODE_BT656 = 0,
	E_MI_VIF_MODE_DIGITAL_CAMERA = 1,
	E_MI_VIF_MODE_BT1120_STANDARD = 2,
	E_MI_VIF_MODE_BT1120_INTERLEAVED = 3,
	E_MI_VIF_MODE_MIPI = 4,
	E_MI_VIF_MODE_MAX = 5,
} MI_VIF_IntfMode_e;
typedef enum {
	E_MI_VIF_HDR_TYPE_OFF = 0,
	E_MI_VIF_HDR_TYPE_VC = 1,
	E_MI_VIF_HDR_TYPE_DOL = 2,
	E_MI_VIF_HDR_TYPE_EMBEDDED = 3,
	E_MI_VIF_HDR_TYPE_LI = 4,
	E_MI_VIF_HDR_TYPE_MAX = 5,
} MI_VIF_HDRType_e;
typedef struct MI_SNR_AttrParallel_s MI_SNR_AttrParallel_t;
typedef struct MI_VIF_SyncAttr_s MI_VIF_SyncAttr_t;
typedef enum {
	E_MI_VIF_PIN_POLAR_POS = 0,
	E_MI_VIF_PIN_POLAR_NEG = 1,
} MI_VIF_Polar_e;
struct MI_VIF_SyncAttr_s {
	MI_VIF_Polar_e eVsyncPolarity;
	MI_VIF_Polar_e eHsyncPolarity;
	MI_VIF_Polar_e ePclkPolarity;
	MI_U32 VsyncDelay;
	MI_U32 HsyncDelay;
	MI_U32 PclkDelay;
};
struct MI_SNR_AttrParallel_s {
	MI_VIF_SyncAttr_t stSyncAttr;
};
typedef struct MI_SNR_MipiAttr_s MI_SNR_MipiAttr_t;
typedef enum {
	E_MI_VIF_INPUT_DATA_VUVU = 0,
	E_MI_VIF_INPUT_DATA_UVUV = 1,
	E_MI_VIF_INPUT_DATA_UYVY = 0,
	E_MI_VIF_INPUT_DATA_VYUY = 1,
	E_MI_VIF_INPUT_DATA_YUYV = 2,
	E_MI_VIF_INPUT_DATA_YVYU = 3,
	E_MI_VIF_INPUT_DATA_MAX = 4,
} MI_VIF_DataYuvSeq_e;
typedef enum {
	E_MI_SNR_HDR_HW_MODE_NONE = 0,
	E_MI_SNR_HDR_HW_MODE_SONY_DOL = 1,
	E_MI_SNR_HDR_HW_MODE_DCG = 2,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW8 = 3,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW10 = 4,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW12 = 5,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW16 = 6,
} MI_SNR_HDRHWMode_e;
struct MI_SNR_MipiAttr_s {
	MI_U32 u32LaneNum;
	MI_U32 u32DataFormat;
	MI_VIF_DataYuvSeq_e eDataYUVOrder;
	MI_U32 u32HsyncMode;
	MI_U32 u32Sampling_delay;
	MI_SNR_HDRHWMode_e eHdrHWmode;
	MI_U32 u32Hdr_Virchn_num;
	MI_U32 u32Long_packet_type[2];
};
typedef struct MI_SNR_AttrBt656_s MI_SNR_AttrBt656_t;
typedef enum {
	E_MI_VIF_CLK_EDGE_SINGLE_UP = 0,
	E_MI_VIF_CLK_EDGE_SINGLE_DOWN = 1,
	E_MI_VIF_CLK_EDGE_DOUBLE = 2,
	E_MI_VIF_CLK_EDGE_MAX = 3,
} MI_VIF_ClkEdge_e;
typedef enum {
	E_MI_VIF_BITORDER_NORMAL = 0,
	E_MI_VIF_BITORDER_REVERSED = 1,
} MI_VIF_BitOrder_e;
struct MI_SNR_AttrBt656_s {
	MI_U32 u32Multiplex_num;
	MI_VIF_SyncAttr_t stSyncAttr;
	MI_VIF_ClkEdge_e eClkEdge;
	MI_VIF_BitOrder_e eBitSwap;
};
typedef union {
	MI_SNR_AttrParallel_t stParallelAttr;
	MI_SNR_MipiAttr_t stMipiAttr;
	MI_SNR_AttrBt656_t stBt656Attr;
} MI_SNR_IntfAttr_u;
struct MI_SNR_PADInfo_s {
	MI_U32 u32PlaneCount;
	MI_VIF_IntfMode_e eIntfMode;
	MI_VIF_HDRType_e eHDRMode;
	MI_SNR_IntfAttr_u unIntfAttr;
};
struct MI_SNR_GetPadInfo_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_SNR_PADInfo_t stPadInfo;
};
typedef struct MI_SNR_GetPlaneInfo_s MI_SNR_GetPlaneInfo_t;
typedef enum {
	E_MI_SYS_PIXEL_BAYERID_RG = 0,
	E_MI_SYS_PIXEL_BAYERID_GR = 1,
	E_MI_SYS_PIXEL_BAYERID_BG = 2,
	E_MI_SYS_PIXEL_BAYERID_GB = 3,
	E_MI_SYS_PIXEL_RGBIR_R0 = 4,
	E_MI_SYS_PIXEL_RGBIR_G0 = 5,
	E_MI_SYS_PIXEL_RGBIR_B0 = 6,
	E_MI_SYS_PIXEL_RGBIR_G1 = 7,
	E_MI_SYS_PIXEL_RGBIR_G2 = 8,
	E_MI_SYS_PIXEL_RGBIR_I0 = 9,
	E_MI_SYS_PIXEL_RGBIR_G3 = 10,
	E_MI_SYS_PIXEL_RGBIR_I1 = 11,
	E_MI_SYS_PIXEL_BAYERID_MAX = 12,
} MI_SYS_BayerId_e;
typedef enum {
	E_MI_SYS_DATA_PRECISION_8BPP = 0,
	E_MI_SYS_DATA_PRECISION_10BPP = 1,
	E_MI_SYS_DATA_PRECISION_12BPP = 2,
	E_MI_SYS_DATA_PRECISION_14BPP = 3,
	E_MI_SYS_DATA_PRECISION_16BPP = 4,
	E_MI_SYS_DATA_PRECISION_MAX = 5,
} MI_SYS_DataPrecision_e;
typedef enum {
	E_MI_SNR_HDR_SOURCE_VC0 = 0,
	E_MI_SNR_HDR_SOURCE_VC1 = 1,
	E_MI_SNR_HDR_SOURCE_VC2 = 2,
	E_MI_SNR_HDR_SOURCE_VC3 = 3,
	E_MI_SNR_HDR_SOURCE_MAX = 4,
} MI_SNR_HDRSrc_e;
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
struct MI_SNR_PlaneInfo_s {
	MI_U32 u32PlaneID;
	MI_S8 s8SensorName[32];
	MI_SYS_WindowRect_t stCapRect;
	MI_SYS_BayerId_e eBayerId;
	MI_SYS_DataPrecision_e ePixPrecision;
	MI_SNR_HDRSrc_e eHdrSrc;
};
struct MI_SNR_GetPlaneInfo_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U32 u32PlaneId;
	MI_SNR_PlaneInfo_t stPlaneInfo;
};
typedef struct MI_SNR_GetPlaneMode_s MI_SNR_GetPlaneMode_t;
struct MI_SNR_GetPlaneMode_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_BOOL bEnable;
};
typedef struct MI_SNR_GetRes_s MI_SNR_GetRes_t;
struct MI_SNR_GetRes_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U8 u8ResIndex;
	MI_SNR_Res_t stSnrRes;
};
typedef struct MI_SNR_QueryResCount_s MI_SNR_QueryResCount_t;
struct MI_SNR_QueryResCount_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U32 u32ResCount;
};
typedef struct MI_SNR_SetFps_s MI_SNR_SetFps_t;
struct MI_SNR_SetFps_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U32 u32Fps;
};
typedef struct MI_SNR_SetOrien_s MI_SNR_SetOrien_t;
struct MI_SNR_SetOrien_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_BOOL bMirror;
	MI_BOOL bFlip;
};
typedef struct MI_SNR_SetPlaneMode_s MI_SNR_SetPlaneMode_t;
struct MI_SNR_SetPlaneMode_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_BOOL bEnable;
};
typedef struct MI_SNR_SetRes_s MI_SNR_SetRes_t;
struct MI_SNR_SetRes_s {
	MI_SNR_PAD_ID_e eSnrPadId;
	MI_U8 u8ResIndex;
};

extern MI_S32 MI_SNR_CustFunction(MI_SNR_PAD_ID_e ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir);
extern MI_S32 MI_SNR_Disable(MI_SNR_PAD_ID_e ePADId);
extern MI_S32 MI_SNR_Enable(MI_SNR_PAD_ID_e ePADId);
extern MI_S32 MI_SNR_GetBT656SrcType(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcType_e *psttype);
extern MI_S32 MI_SNR_GetCurRes(MI_SNR_PAD_ID_e ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes);
extern MI_S32 MI_SNR_GetFps(MI_SNR_PAD_ID_e ePADId, MI_U32 *pFps);
extern MI_S32 MI_SNR_GetOrien(MI_SNR_PAD_ID_e ePADId, MI_BOOL *bMirror, MI_BOOL *bFlip);
extern MI_S32 MI_SNR_GetPadInfo(MI_SNR_PAD_ID_e ePADId, MI_SNR_PADInfo_t *pstPadInfo);
extern MI_S32 MI_SNR_GetPlaneInfo(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo);
extern MI_S32 MI_SNR_GetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL *pbEnable);
extern MI_S32 MI_SNR_GetRes(MI_SNR_PAD_ID_e ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes);
extern MI_S32 MI_SNR_QueryResCount(MI_SNR_PAD_ID_e ePADId, MI_U32 *pu32ResCount);
extern MI_S32 MI_SNR_SetFps(MI_SNR_PAD_ID_e ePADId, MI_U32 u32Fps);
extern MI_S32 MI_SNR_SetOrien(MI_SNR_PAD_ID_e ePADId, MI_BOOL bMirror, MI_BOOL bFlip);
extern MI_S32 MI_SNR_SetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL bEnable);
extern MI_S32 MI_SNR_SetRes(MI_SNR_PAD_ID_e ePADId, MI_U8 u8ResIdx);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);

extern __attribute__((visibility("hidden"))) int midev_fd;
#endif
