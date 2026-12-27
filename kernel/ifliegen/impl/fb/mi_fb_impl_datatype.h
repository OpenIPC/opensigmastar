#ifndef _MI_FB_IMPL_DATATYPE_H_
#define _MI_FB_IMPL_DATATYPE_H_

typedef struct MI_FB_ColorKey_s MI_FB_ColorKey_t;
typedef struct MI_FB_GlobalAlpha_s MI_FB_GlobalAlpha_t;
typedef struct MI_FB_IMPL_Buf_s MI_FB_IMPL_Buf_t;
typedef struct MI_FB_IMPL_DeviceOps_s MI_FB_IMPL_DeviceOps_t;
typedef struct MI_FB_IMPL_Device_s MI_FB_IMPL_Device_t;
typedef struct MI_FB_IMPL_HwCap_s MI_FB_IMPL_HwCap_t;
typedef struct MI_FB_IMPL_HwCursorOps_s MI_FB_IMPL_HwCursorOps_t;
typedef struct MI_FB_IMPL_HwCursor_s MI_FB_IMPL_HwCursor_t;
typedef struct MI_FB_IMPL_ModInfo_s MI_FB_IMPL_ModInfo_t;
typedef struct MI_FB_IMPL_ModRefOpsParam_s MI_FB_IMPL_ModRefOpsParam_t;
typedef struct MI_FB_Rectangle_s MI_FB_Rectangle_t;
typedef struct cJSON cJSON;
typedef struct mi_sys_DebugHandle_s mi_sys_DebugHandle_t;

#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"
#include "mi_sys_internal_rel.h"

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
    void (*fpEndTransaction)(struct MI_FB_IMPL_HwCursor_s *);
    MI_S32 (*fpSetWindow)(struct MI_FB_IMPL_Device_s *, const MI_U8, const MI_U32, const MI_U32, const MI_FB_IMPL_Buf_t *);
    MI_S32 (*fpSetAlpha)(struct MI_FB_IMPL_HwCursor_s *, const MI_FB_GlobalAlpha_t *);
    MI_S32 (*fpSetColorKey)(struct MI_FB_IMPL_HwCursor_s *, const MI_FB_ColorKey_t *);
    MI_S32 (*fpSetCmap)(struct MI_FB_IMPL_HwCursor_s *, const MI_FB_Cmap_t *);
    MI_S32 (*fpSetShow)(struct MI_FB_IMPL_HwCursor_s *, const MI_BOOL);
    MI_S32 (*fpDumpPathInfo)(struct MI_FB_IMPL_HwCursor_s *, mi_sys_DebugHandle_t);
    MS_S32 (*fpResume)(struct MI_FB_IMPL_HwCursor_s *);
    MS_S32 (*fpSuspend)(struct MI_FB_IMPL_HwCursor_s *);
};

typedef struct MI_FB_IMPL_HwCursorOps_s MI_FB_IMPL_HwCursorOps_t;

struct MI_FB_IMPL_HwCap_s
{
    MI_U16 u16XPosAlign;
    MI_U16 u16YPosAlign;
    MI_U16 u16WidthAlign;
    MI_U16 u16HeightAlign;
    MI_U16 u16PitchAlign;
    MHAL_RGN_ScaleUpType_e eScaleUpType;
    MI_BOOL bSupportCompression;
};

typedef struct MI_FB_IMPL_HwCap_s MI_FB_IMPL_HwCap_t;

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
    MI_VIRT virUsrCursorVaddr[2];
    MI_U8 u8DstbufIdx;
    MI_FB_ColorFmt_e ePixelFmt;
    MI_BOOL bInitialized;
    MI_BOOL bShown;
    MI_U16 u16BitsPerPixel;
    MI_FB_IMPL_HwCap_t stHwCap;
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
    MI_S32 (*fpDumpPathInfo)(struct MI_FB_IMPL_Device_s *, mi_sys_DebugHandle_t);
    MI_S32 (*fpSetTimingSyncOnOff)(struct MI_FB_IMPL_Device_s *, MI_BOOL);
    MS_S32 (*fpResume)(struct MI_FB_IMPL_Device_s *);
    MS_S32 (*fpSuspend)(struct MI_FB_IMPL_Device_s *);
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
    MI_BOOL bInitialized;
    MI_PHY phyAddr;
    MI_PHY imiAddr;
    MI_VIRT virtAddr;
    MI_U32 u32MemLen;
    MI_U32 u32ScreenWidth;
    MI_U32 u32ScreenHeight;
    MI_U32 u32RefCnt;
    MI_BOOL bMaskPan;
    MI_U32 u32PseudoPalette[16];
    MI_FB_OutputColorSpace_e eOutputColorSpace;
    MI_FB_DstDisplayplane_e eFbDestDisplayPlane;
    MI_BOOL bPremultiply;
    MI_U16 u16BitsPerPixel;
    MI_FB_IMPL_HwCursor_t *pstHwCursor;
    CamOsTsem_t stProcessSem;
    MI_FB_IMPL_HwCap_t stHwCap;
    MI_BOOL bKernelMode;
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
