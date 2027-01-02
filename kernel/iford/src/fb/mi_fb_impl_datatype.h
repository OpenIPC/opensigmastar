#ifndef _IMPL_FB_MI_FB_IMPL_DATATYPE_H_
#define _IMPL_FB_MI_FB_IMPL_DATATYPE_H_

#include "common/cjson.h"
#include "sys/mi_sys_internal_rel.h"
#include "mhal_common.h"
#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"

struct MI_FB_IMPL_Device_s;
struct MI_FB_IMPL_HwCursor_s;

typedef enum
{
    E_MI_FB_OVERLAY_DISP_PATH = 0,
    E_MI_FB_OVERLAY_VIDEO_PATH = 1,
    E_MI_FB_OVERLAY_INVALID = 2,
} MI_FB_OverlayPath_e;

struct MI_FB_IMPL_Buf_s
{
    MI_U32 u32HotSpotX;
    MI_U32 u32HotSpotY;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Stride;
    MI_FB_ColorFmt_e eColorFmt;
};

typedef struct MI_FB_IMPL_Buf_s MI_FB_IMPL_Buf_t;

struct MI_FB_IMPL_HwCursorOps_s
{
    MI_S32 (*fpConfig)(struct MI_FB_IMPL_HwCursor_s *, cJSON *);
    MI_S32 (*fpInit)(struct MI_FB_IMPL_Device_s *);
    MI_S32 (*fpDeinit)(struct MI_FB_IMPL_HwCursor_s *);
    MI_S32 (*fpSetWindow)(struct MI_FB_IMPL_Device_s *, const MI_U8, const MI_U32, const MI_U32, const MI_FB_IMPL_Buf_t *);
    MI_S32 (*fpSetAlpha)(struct MI_FB_IMPL_HwCursor_s *, const MI_FB_GlobalAlpha_t *);
    MI_S32 (*fpSetColorKey)(struct MI_FB_IMPL_HwCursor_s *, const MI_FB_ColorKey_t *);
    MI_S32 (*fpSetCmap)(struct MI_FB_IMPL_HwCursor_s *, const MI_FB_Cmap_t *);
    MI_S32 (*fpSetShow)(struct MI_FB_IMPL_HwCursor_s *, const MI_BOOL);
    MI_S32 (*fpDumpPathInfo)(struct MI_FB_IMPL_HwCursor_s *, MI_SYS_DEBUG_HANDLE_t);
    MS_S32 (*fpResume)(struct MI_FB_IMPL_HwCursor_s *);
};

typedef struct MI_FB_IMPL_HwCursorOps_s MI_FB_IMPL_HwCursorOps_t;

struct MI_FB_IMPL_HwCursor_s
{
    MI_FB_IMPL_HwCursorOps_t stHwCursorOps;
    MI_U16 u16PositionX;
    MI_U16 u16PositionY;
    MI_U16 u16HotSpotX;
    MI_U16 u16HotSpotY;
    MI_U16 u16IconWidth;
    MI_U16 u16IconHeight;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_FB_ColorKey_t stClrKey;
    MI_PHY phyHwCursorAddr[2];
    MI_VIRT virHwCursorVaddr[2];
    MI_U8 u8DstbufIdx;
    MI_FB_ColorFmt_e ePixelFmt;
    MI_BOOL bInitialized;
    MI_BOOL bShown;
};

typedef struct MI_FB_IMPL_HwCursor_s MI_FB_IMPL_HwCursor_t;

struct MI_FB_IMPL_DeviceOps_s
{
    MI_S32 (*fpConfig)(struct MI_FB_IMPL_Device_s *, cJSON *);
    MI_S32 (*fpInit)(struct MI_FB_IMPL_Device_s *);
    MI_S32 (*fpDeinit)(struct MI_FB_IMPL_Device_s *);
    void (*fpEndTransaction)(struct MI_FB_IMPL_Device_s *);
    void (*fpTryReserveMem)(struct MI_FB_IMPL_Device_s *, MI_U8 *);
    MI_S32 (*fpSetWindow)(struct MI_FB_IMPL_Device_s *, MI_FB_Rectangle_t *, const MI_FB_IMPL_Buf_t *);
    MI_S32 (*fpSetAlpha)(struct MI_FB_IMPL_Device_s *, const MI_FB_GlobalAlpha_t *);
    MI_S32 (*fpSetColorKey)(struct MI_FB_IMPL_Device_s *, const MI_FB_ColorKey_t *);
    MI_S32 (*fpSetCmap)(struct MI_FB_IMPL_Device_s *, const MI_FB_Cmap_t *);
    MI_S32 (*fpSetShow)(struct MI_FB_IMPL_Device_s *, const MI_BOOL);
    MI_S32 (*fpSetCompressionInfo)(struct MI_FB_IMPL_Device_s *, const MI_FB_Compression_t *);
    MI_S32 (*fpGetScreenSize)(struct MI_FB_IMPL_Device_s *, MI_U32 *, MI_U32 *);
    MI_S32 (*fpDumpPathInfo)(struct MI_FB_IMPL_Device_s *, MI_SYS_DEBUG_HANDLE_t);
    MI_S32 (*fpSetTimingSyncOnOff)(struct MI_FB_IMPL_Device_s *, MI_BOOL);
    MS_S32 (*fpResume)(struct MI_FB_IMPL_Device_s *);
};

typedef struct MI_FB_IMPL_DeviceOps_s MI_FB_IMPL_DeviceOps_t;

struct MI_FB_IMPL_Device_s
{
    MI_SYS_DRV_HANDLE hFbModHandle;
    MI_FB_IMPL_DeviceOps_t stDeviceOps;
    MI_FB_FixScreenInfo_t stFixScreenInfo;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
    MI_FB_Cmap_t stCmap;
    MI_FB_Rectangle_t stRect;
    MI_FB_IMPL_Buf_t stBuf;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_FB_ColorKey_t stClrKey;
    MI_FB_Compression_t stCompression;
    MI_FB_OverlayPath_e eOverlayPath;
    MI_FB_ColorFmt_e ePixelFmt;
    MI_BOOL bShown;
    MI_PHY phyAddr;
    MI_PHY imiAddr;
    MI_VIRT virtAddr;
    MI_U32 u32ScreenWidth;
    MI_U32 u32ScreenHeight;
    MI_U32 u32RefCnt;
    MI_BOOL bMaskPan;
    MI_U32 u32PseudoPalette[16];
    MI_FB_OutputColorSpace_e eOutputColorSpace;
    MI_FB_DstDisplayplane_e eFbDestDisplayPlane;
    MI_BOOL bPremultiply;
    MI_FB_IMPL_HwCursor_t *pstHwCursor;
};

typedef struct MI_FB_IMPL_Device_s MI_FB_IMPL_Device_t;

struct MI_FB_IMPL_ModInfo_s
{
    MI_BOOL bInited;
    MI_U32 u32RefCnt;
    MI_U32 u32DevCnt;
    MI_FB_IMPL_Device_t **ppstDevice;
};

typedef struct MI_FB_IMPL_ModInfo_s MI_FB_IMPL_ModInfo_t;

struct MI_FB_IMPL_ModRefOpsParam_s
{
    MI_U8 *pu8ReservedMemName;
    void (*pGetDevice)(MI_U8, MI_FB_IMPL_Device_t **);
};

typedef struct MI_FB_IMPL_ModRefOpsParam_s MI_FB_IMPL_ModRefOpsParam_t;

#endif
