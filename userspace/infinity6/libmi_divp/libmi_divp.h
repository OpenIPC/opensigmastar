/*
 * Types, prototypes and globals of libmi_divp.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_DIVP_H
#define LIBMI_DIVP_H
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

struct MI_DIVP_ChnAttr_s;
struct MI_DIVP_OutputPortAttr_s;
struct MI_DIVP_ChnAttrParams_s;
struct MI_SYS_WindowRect_s;
struct MI_DIVP_OutputPortAttrParams_s;

typedef int MI_S32;
typedef MI_S32 MI_DIVP_CHN;
typedef struct MI_DIVP_ChnAttr_s MI_DIVP_ChnAttr_t;
typedef struct MI_DIVP_OutputPortAttr_s MI_DIVP_OutputPortAttr_t;
typedef struct MI_DIVP_ChnAttrParams_s MI_DIVP_ChnAttrParams_t;
typedef unsigned int MI_U32;
typedef enum {
	E_MI_DIVP_TNR_LEVEL_OFF = 0,
	E_MI_DIVP_TNR_LEVEL_LOW = 1,
	E_MI_DIVP_TNR_LEVEL_MIDDLE = 2,
	E_MI_DIVP_TNR_LEVEL_HIGH = 3,
	E_MI_DIVP_TNR_LEVEL_NUM = 4,
} MI_DIVP_TnrLevel_e;
typedef enum {
	E_MI_DIVP_DI_TYPE_OFF = 0,
	E_MI_DIVP_DI_TYPE_2D = 1,
	E_MI_DIVP_DI_TYPE_3D = 2,
	E_MI_DIVP_DI_TYPE_NUM = 3,
} MI_DIVP_DiType_e;
typedef enum {
	E_MI_SYS_ROTATE_NONE = 0,
	E_MI_SYS_ROTATE_90 = 1,
	E_MI_SYS_ROTATE_180 = 2,
	E_MI_SYS_ROTATE_270 = 3,
	E_MI_SYS_ROTATE_NUM = 4,
} MI_SYS_Rotate_e;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef unsigned short MI_U16;
struct MI_SYS_WindowRect_s {
	MI_U16 u16X;
	MI_U16 u16Y;
	MI_U16 u16Width;
	MI_U16 u16Height;
};
typedef unsigned char MI_BOOL;
struct MI_DIVP_ChnAttr_s {
	MI_U32 u32MaxWidth;
	MI_U32 u32MaxHeight;
	MI_DIVP_TnrLevel_e eTnrLevel;
	MI_DIVP_DiType_e eDiType;
	MI_SYS_Rotate_e eRotateType;
	MI_SYS_WindowRect_t stCropRect;
	MI_BOOL bHorMirror;
	MI_BOOL bVerMirror;
};
struct MI_DIVP_ChnAttrParams_s {
	MI_DIVP_CHN DivpChn;
	MI_DIVP_ChnAttr_t stChnAttr;
};
typedef struct MI_DIVP_OutputPortAttrParams_s MI_DIVP_OutputPortAttrParams_t;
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
	E_MI_SYS_COMPRESS_MODE_NONE = 0,
	E_MI_SYS_COMPRESS_MODE_SEG = 1,
	E_MI_SYS_COMPRESS_MODE_LINE = 2,
	E_MI_SYS_COMPRESS_MODE_FRAME = 3,
	E_MI_SYS_COMPRESS_MODE_BUTT = 4,
} MI_SYS_CompressMode_e;
struct MI_DIVP_OutputPortAttr_s {
	MI_U32 u32Width;
	MI_U32 u32Height;
	MI_SYS_PixelFormat_e ePixelFormat;
	MI_SYS_CompressMode_e eCompMode;
};
struct MI_DIVP_OutputPortAttrParams_s {
	MI_DIVP_CHN DivpChn;
	MI_DIVP_OutputPortAttr_t stOutputPortAttr;
};

extern MI_S32 MI_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);
extern MI_S32 MI_DIVP_DestroyChn(MI_DIVP_CHN DivpChn);
extern MI_S32 MI_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);
extern MI_S32 MI_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr);
extern MI_S32 MI_DIVP_RefreshChn(MI_DIVP_CHN DivpChn);
extern MI_S32 MI_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);
extern MI_S32 MI_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr);
extern MI_S32 MI_DIVP_StartChn(MI_DIVP_CHN DivpChn);
extern MI_S32 MI_DIVP_StopChn(MI_DIVP_CHN DivpChn);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);

extern __attribute__((visibility("hidden"))) int midev_fd;
#endif
