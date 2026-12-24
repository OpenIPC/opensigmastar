/*
 * Types, prototypes and globals of libmi_vif.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_VIF_H
#define LIBMI_VIF_H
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

struct MI_VIF_ChnPortAttr_s;
struct MI_VIF_DevAttr_s;
struct MI_VIF_ChnPortStat_s;
struct MI_VIF_VIFDev2SnrPadMuxConf_s;
struct MI_VIF_DisableChnPort_s;
struct MI_VIF_DisableDev_s;
struct MI_VIF_EnableChnPort_s;
struct MI_VIF_EnableDev_s;
struct MI_VIF_GetChnPortAttr_s;
struct MI_SYS_WindowRect_s;
struct MI_SYS_WindowSize_s;
struct MI_VIF_GetDevAttr_s;
struct MI_VIF_SyncAttr_s;
struct MI_VIF_Query_s;
struct MI_VIF_SetChnPortAttr_s;
struct MI_VIF_Dev2SnrPadMux_s;
struct MI_VIF_SetDevAttr_s;

typedef int MI_VIF_CHN;
typedef int MI_VIF_PORT;
typedef int MI_S32;
typedef MI_S32 MI_VIF_DEV;
typedef struct MI_VIF_ChnPortAttr_s MI_VIF_ChnPortAttr_t;
typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef struct MI_VIF_ChnPortStat_s MI_VIF_ChnPortStat_t;
typedef struct MI_VIF_VIFDev2SnrPadMuxConf_s MI_VIF_Dev2SnrPadMuxCfg_t;
typedef unsigned char MI_U8;
typedef struct MI_VIF_DisableChnPort_s MI_VIF_DisableChnPort_t;
struct MI_VIF_DisableChnPort_s {
	MI_VIF_CHN u32VifChn;
	MI_VIF_PORT u32ChnPort;
};
typedef struct MI_VIF_DisableDev_s MI_VIF_DisableDev_t;
struct MI_VIF_DisableDev_s {
	MI_VIF_DEV u32VifDev;
};
typedef struct MI_VIF_EnableChnPort_s MI_VIF_EnableChnPort_t;
struct MI_VIF_EnableChnPort_s {
	MI_VIF_CHN u32VifChn;
	MI_VIF_PORT u32ChnPort;
};
typedef struct MI_VIF_EnableDev_s MI_VIF_EnableDev_t;
struct MI_VIF_EnableDev_s {
	MI_VIF_DEV u32VifDev;
};
typedef struct MI_VIF_GetChnPortAttr_s MI_VIF_GetChnPortAttr_t;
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
typedef enum {
	E_MI_SYS_FIELDTYPE_NONE = 0,
	E_MI_SYS_FIELDTYPE_TOP = 1,
	E_MI_SYS_FIELDTYPE_BOTTOM = 2,
	E_MI_SYS_FIELDTYPE_BOTH = 3,
	E_MI_SYS_FIELDTYPE_NUM = 4,
} MI_SYS_FieldType_e;
typedef enum {
	E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE = 0,
	E_MI_SYS_FRAME_SCAN_MODE_INTERLACE = 1,
	E_MI_SYS_FRAME_SCAN_MODE_MAX = 2,
} MI_SYS_FrameScanMode_e;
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
	E_MI_VIF_FRAMERATE_FULL = 0,
	E_MI_VIF_FRAMERATE_HALF = 1,
	E_MI_VIF_FRAMERATE_QUARTER = 2,
	E_MI_VIF_FRAMERATE_OCTANT = 3,
	E_MI_VIF_FRAMERATE_THREE_QUARTERS = 4,
	E_MI_VIF_FRAMERATE_MAX = 5,
} MI_VIF_FrameRate_e;
typedef unsigned int MI_U32;
struct MI_VIF_ChnPortAttr_s {
	MI_SYS_WindowRect_t stCapRect;
	MI_SYS_WindowSize_t stDestSize;
	MI_SYS_FieldType_e eCapSel;
	MI_SYS_FrameScanMode_e eScanMode;
	MI_SYS_PixelFormat_e ePixFormat;
	MI_VIF_FrameRate_e eFrameRate;
	MI_U32 u32FrameModeLineCount;
};
struct MI_VIF_GetChnPortAttr_s {
	MI_VIF_CHN u32VifChn;
	MI_VIF_PORT u32ChnPort;
	MI_VIF_ChnPortAttr_t stAttr;
};
typedef struct MI_VIF_GetDevAttr_s MI_VIF_GetDevAttr_t;
typedef enum {
	E_MI_VIF_MODE_BT656 = 0,
	E_MI_VIF_MODE_DIGITAL_CAMERA = 1,
	E_MI_VIF_MODE_BT1120_STANDARD = 2,
	E_MI_VIF_MODE_BT1120_INTERLEAVED = 3,
	E_MI_VIF_MODE_MIPI = 4,
	E_MI_VIF_MODE_MAX = 5,
} MI_VIF_IntfMode_e;
typedef enum {
	E_MI_VIF_WORK_MODE_1MULTIPLEX = 0,
	E_MI_VIF_WORK_MODE_2MULTIPLEX = 1,
	E_MI_VIF_WORK_MODE_4MULTIPLEX = 2,
	E_MI_VIF_WORK_MODE_RGB_REALTIME = 3,
	E_MI_VIF_WORK_MODE_RGB_FRAMEMODE = 4,
	E_MI_VIF_WORK_MODE_MAX = 5,
} MI_VIF_WorkMode_e;
typedef enum {
	E_MI_VIF_HDR_TYPE_OFF = 0,
	E_MI_VIF_HDR_TYPE_VC = 1,
	E_MI_VIF_HDR_TYPE_DOL = 2,
	E_MI_VIF_HDR_TYPE_EMBEDDED = 3,
	E_MI_VIF_HDR_TYPE_LI = 4,
	E_MI_VIF_HDR_TYPE_MAX = 5,
} MI_VIF_HDRType_e;
typedef enum {
	E_MI_VIF_CLK_EDGE_SINGLE_UP = 0,
	E_MI_VIF_CLK_EDGE_SINGLE_DOWN = 1,
	E_MI_VIF_CLK_EDGE_DOUBLE = 2,
	E_MI_VIF_CLK_EDGE_MAX = 3,
} MI_VIF_ClkEdge_e;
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
	E_MI_VIF_BITORDER_NORMAL = 0,
	E_MI_VIF_BITORDER_REVERSED = 1,
} MI_VIF_BitOrder_e;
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
struct MI_VIF_DevAttr_s {
	MI_VIF_IntfMode_e eIntfMode;
	MI_VIF_WorkMode_e eWorkMode;
	MI_VIF_HDRType_e eHDRType;
	MI_VIF_ClkEdge_e eClkEdge;
	MI_VIF_DataYuvSeq_e eDataSeq;
	MI_VIF_BitOrder_e eBitOrder;
	MI_VIF_SyncAttr_t stSyncAttr;
};
struct MI_VIF_GetDevAttr_s {
	MI_VIF_DEV u32VifDev;
	MI_VIF_DevAttr_t stDevAttr;
};
typedef struct MI_VIF_Query_s MI_VIF_Query_t;
typedef unsigned char MI_BOOL;
struct MI_VIF_ChnPortStat_s {
	MI_BOOL bEnable;
	MI_U32 u32IntCnt;
	MI_U32 u32FrameRate;
	MI_U32 u32LostInt;
	MI_U32 u32VbFail;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
};
struct MI_VIF_Query_s {
	MI_VIF_CHN u32VifChn;
	MI_VIF_PORT u32ChnPort;
	MI_VIF_ChnPortStat_t stStat;
};
typedef struct MI_VIF_SetChnPortAttr_s MI_VIF_SetChnPortAttr_t;
struct MI_VIF_SetChnPortAttr_s {
	MI_VIF_CHN u32VifChn;
	MI_VIF_PORT u32ChnPort;
	MI_VIF_ChnPortAttr_t stAttr;
};
typedef struct MI_VIF_Dev2SnrPadMux_s MI_VIF_Dev2SnrPadMux_t;
struct MI_VIF_Dev2SnrPadMux_s {
	MI_U8 u8Length;
	MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap;
};
typedef struct MI_VIF_SetDevAttr_s MI_VIF_SetDevAttr_t;
struct MI_VIF_SetDevAttr_s {
	MI_VIF_DEV u32VifDev;
	MI_VIF_DevAttr_t stDevAttr;
};
typedef enum {
	E_MI_VIF_SNRPAD_ID_0 = 0,
	E_MI_VIF_SNRPAD_ID_1 = 1,
	E_MI_VIF_SNRPAD_ID_2 = 2,
	E_MI_VIF_SNRPAD_ID_3 = 3,
	E_MI_VIF_SNRPAD_ID_MAX = 4,
	E_MI_VIF_SNRPAD_ID_NA = 255,
} MI_VIF_SNRPad_e;
struct MI_VIF_VIFDev2SnrPadMuxConf_s {
	MI_VIF_SNRPad_e eSensorPadID;
	MI_U32 u32PlaneID;
};

extern MI_S32 MI_VIF_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);
extern MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev);
extern MI_S32 MI_VIF_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);
extern MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev);
extern MI_S32 MI_VIF_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
extern MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
extern MI_S32 MI_VIF_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat);
extern MI_S32 MI_VIF_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
extern MI_S32 MI_VIF_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length);
extern MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);

extern __attribute__((visibility("hidden"))) int midev_fd;
#endif
