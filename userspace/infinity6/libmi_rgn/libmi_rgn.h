/*
 * Types, prototypes and globals of libmi_rgn.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_RGN_H
#define LIBMI_RGN_H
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

struct MI_RGN_ChnPort_s;
struct MI_RGN_ChnPortParam_s;
struct MI_RGN_Attr_s;
struct MI_RGN_CanvasInfo_s;
struct MI_RGN_PaletteTable_s;
struct MI_RGN_Size_s;
struct MI_RGN_Bitmap_s;
struct MI_RGN_CanvasUserAddr_s;
struct MI_RGN_AttachToChnPara_s;
struct MI_RGN_Point_s;
struct MI_RGN_CoverChnPortParam_s;
struct MI_RGN_OsdChnPortParam_s;
struct MI_RGN_OsdAlphaAttr_s;
struct MI_RGN_OsdArgb1555Alpha_s;
struct MI_RGN_OsdInvertColorAttr_s;
struct MI_RGN_CreatePara_s;
struct MI_RGN_OsdInitParam_s;
struct MI_RGN_DetachFromChnPara_s;
struct MI_RGN_GetCanvasInfoPara_s;
struct MI_RGN_ScaleRectPara_s;
struct MI_RGN_SetBitMapPara_s;
struct MI_RGN_PaletteElement_s;

typedef unsigned int MI_U32;
typedef MI_U32 MI_RGN_HANDLE;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;
typedef int MI_S32;
typedef struct MI_RGN_Attr_s MI_RGN_Attr_t;
typedef struct MI_RGN_CanvasInfo_s MI_RGN_CanvasInfo_t;
typedef struct MI_RGN_PaletteTable_s MI_RGN_PaletteTable_t;
typedef struct MI_RGN_Size_s MI_RGN_Size_t;
typedef struct MI_RGN_Bitmap_s MI_RGN_Bitmap_t;
typedef unsigned long long MI_PHY;
typedef unsigned char MI_BOOL;
typedef struct MI_RGN_CanvasUserAddr_s MI_RGN_CanvasUserAddr_t;
struct MI_RGN_CanvasUserAddr_s {
	void *pUsrAddr;
	MI_U32 u32Size;
};
typedef unsigned int u32;
typedef struct {
	u32 nPriv[16];
} CamOsTsem_t;
_Static_assert(sizeof(CamOsTsem_t) == 64, "CamOsTsem_t");
typedef struct MI_RGN_AttachToChnPara_s MI_RGN_AttachToChnPara_t;
typedef enum {
	E_MI_RGN_MODID_VPE = 0,
	E_MI_RGN_MODID_DIVP = 1,
	E_MI_RGN_MODID_LDC = 2,
	E_MI_RGN_MODID_MAX = 3,
} MI_RGN_ModId_e;
struct MI_RGN_ChnPort_s {
	MI_RGN_ModId_e eModId;
	MI_S32 s32DevId;
	MI_S32 s32ChnId;
	MI_S32 s32OutputPortId;
};
typedef struct MI_RGN_Point_s MI_RGN_Point_t;
struct MI_RGN_Point_s {
	MI_U32 u32X;
	MI_U32 u32Y;
};
typedef struct MI_RGN_CoverChnPortParam_s MI_RGN_CoverChnPortParam_t;
struct MI_RGN_Size_s {
	MI_U32 u32Width;
	MI_U32 u32Height;
};
struct MI_RGN_CoverChnPortParam_s {
	MI_U32 u32Layer;
	MI_RGN_Size_t stSize;
	MI_U32 u32Color;
};
typedef struct MI_RGN_OsdChnPortParam_s MI_RGN_OsdChnPortParam_t;
typedef struct MI_RGN_OsdAlphaAttr_s MI_RGN_OsdAlphaAttr_t;
typedef enum {
	E_MI_RGN_PIXEL_ALPHA = 0,
	E_MI_RGN_CONSTANT_ALPHA = 1,
} MI_RGN_AlphaMode_e;
typedef struct MI_RGN_OsdArgb1555Alpha_s MI_RGN_OsdArgb1555Alpha_t;
typedef unsigned char MI_U8;
struct MI_RGN_OsdArgb1555Alpha_s {
	MI_U8 u8BgAlpha;
	MI_U8 u8FgAlpha;
};
typedef union {
	MI_RGN_OsdArgb1555Alpha_t stArgb1555Alpha;
	MI_U8 u8ConstantAlpha;
} MI_RGN_AlphaModePara_u;
struct MI_RGN_OsdAlphaAttr_s {
	MI_RGN_AlphaMode_e eAlphaMode;
	MI_RGN_AlphaModePara_u stAlphaPara;
};
typedef struct MI_RGN_OsdInvertColorAttr_s MI_RGN_OsdInvertColorAttr_t;
typedef enum {
	E_MI_RGN_ABOVE_LUMA_THRESHOLD = 0,
	E_MI_RGN_BELOW_LUMA_THRESHOLD = 1,
	E_MI_RGN_LUMA_THRESHOLD_BUTT = 2,
} MI_RGN_InvertColorMode_e;
typedef unsigned short MI_U16;
struct MI_RGN_OsdInvertColorAttr_s {
	MI_BOOL bEnableColorInv;
	MI_RGN_InvertColorMode_e eInvertColorMode;
	MI_U16 u16LumaThreshold;
	MI_U16 u16WDivNum;
	MI_U16 u16HDivNum;
};
struct MI_RGN_OsdChnPortParam_s {
	MI_U32 u32Layer;
	MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
	MI_RGN_OsdInvertColorAttr_t stColorInvertAttr;
};
typedef union {
	MI_RGN_CoverChnPortParam_t stCoverChnPort;
	MI_RGN_OsdChnPortParam_t stOsdChnPort;
} MI_RGN_ChnPortParamUnion_u;
struct MI_RGN_ChnPortParam_s {
	MI_BOOL bShow;
	MI_RGN_Point_t stPoint;
	MI_RGN_ChnPortParamUnion_u unPara;
};
struct MI_RGN_AttachToChnPara_s {
	MI_RGN_HANDLE hHandle;
	MI_RGN_ChnPort_t stChnPort;
	MI_RGN_ChnPortParam_t stChnAttr;
};
typedef struct MI_RGN_CreatePara_s MI_RGN_CreatePara_t;
typedef enum {
	E_MI_RGN_TYPE_OSD = 0,
	E_MI_RGN_TYPE_COVER = 1,
	E_MI_RGN_TYPE_MAX = 2,
} MI_RGN_Type_e;
typedef struct MI_RGN_OsdInitParam_s MI_RGN_OsdInitParam_t;
typedef enum {
	E_MI_RGN_PIXEL_FORMAT_ARGB1555 = 0,
	E_MI_RGN_PIXEL_FORMAT_ARGB4444 = 1,
	E_MI_RGN_PIXEL_FORMAT_I2 = 2,
	E_MI_RGN_PIXEL_FORMAT_I4 = 3,
	E_MI_RGN_PIXEL_FORMAT_I8 = 4,
	E_MI_RGN_PIXEL_FORMAT_RGB565 = 5,
	E_MI_RGN_PIXEL_FORMAT_ARGB8888 = 6,
	E_MI_RGN_PIXEL_FORMAT_MAX = 7,
} MI_RGN_PixelFormat_e;
struct MI_RGN_OsdInitParam_s {
	MI_RGN_PixelFormat_e ePixelFmt;
	MI_RGN_Size_t stSize;
};
struct MI_RGN_Attr_s {
	MI_RGN_Type_e eType;
	MI_RGN_OsdInitParam_t stOsdInitParam;
};
struct MI_RGN_CreatePara_s {
	MI_RGN_HANDLE hHandle;
	MI_RGN_Attr_t stRegion;
};
typedef struct MI_RGN_DetachFromChnPara_s MI_RGN_DetachFromChnPara_t;
struct MI_RGN_DetachFromChnPara_s {
	MI_RGN_HANDLE hHandle;
	MI_RGN_ChnPort_t stChnPort;
};
typedef struct MI_RGN_GetCanvasInfoPara_s MI_RGN_GetCanvasInfoPara_t;
typedef unsigned long MI_VIRT;
struct MI_RGN_CanvasInfo_s {
	MI_PHY phyAddr;
	MI_VIRT virtAddr;
	MI_RGN_Size_t stSize;
	MI_U32 u32Stride;
	MI_RGN_PixelFormat_e ePixelFmt;
};
struct MI_RGN_GetCanvasInfoPara_s {
	MI_RGN_HANDLE hHandle;
	MI_RGN_CanvasInfo_t stCanvasInfo;
};
typedef struct MI_RGN_ScaleRectPara_s MI_RGN_ScaleRectPara_t;
struct MI_RGN_ScaleRectPara_s {
	MI_RGN_ChnPort_t stChnPort;
	MI_RGN_Size_t stCanvasSize;
	MI_RGN_Size_t stScreenSize;
};
typedef struct MI_RGN_SetBitMapPara_s MI_RGN_SetBitMapPara_t;
struct MI_RGN_Bitmap_s {
	MI_RGN_PixelFormat_e ePixelFormat;
	MI_RGN_Size_t stSize;
	void *pData;
};
struct MI_RGN_SetBitMapPara_s {
	MI_RGN_HANDLE hHandle;
	MI_RGN_Bitmap_t stBitmap;
};
typedef struct MI_RGN_PaletteElement_s MI_RGN_PaletteElement_t;
struct MI_RGN_PaletteElement_s {
	MI_U8 u8Alpha;
	MI_U8 u8Red;
	MI_U8 u8Green;
	MI_U8 u8Blue;
};
struct MI_RGN_PaletteTable_s {
	MI_RGN_PaletteElement_t astElement[256];
};

extern MI_S32 MI_RGN_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr);
extern MI_S32 MI_RGN_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion);
extern MI_S32 MI_RGN_DeInit(void);
extern MI_S32 MI_RGN_Destroy(MI_RGN_HANDLE hHandle);
extern MI_S32 MI_RGN_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort);
extern MI_S32 MI_RGN_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion);
extern MI_S32 MI_RGN_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo);
extern MI_S32 MI_RGN_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr);
extern MI_S32 MI_RGN_Init(MI_RGN_PaletteTable_t *pstPaletteTable);
extern MI_S32 MI_RGN_ScaleRect(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasSize, MI_RGN_Size_t *pstScreenSize);
extern MI_S32 MI_RGN_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap);
extern MI_S32 MI_RGN_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr);
extern MI_S32 MI_RGN_UpdateCanvas(MI_RGN_HANDLE hHandle);
__attribute__((visibility("hidden"))) int _MI_WRAPPER_DEVICE_Open(void);
extern MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length);
extern MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
extern MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);

extern __attribute__((visibility("hidden"))) int midev_fd;
extern __attribute__((visibility("hidden"))) MI_RGN_CanvasUserAddr_t _gstCanvasUsrAddr[1024];
extern __attribute__((visibility("hidden"))) pthread_mutex_t _gstCanvasAddrMutex;
#endif
