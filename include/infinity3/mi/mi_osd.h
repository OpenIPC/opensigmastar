#ifndef __MI_OSD_H__
#define __MI_OSD_H__

#include "mi_common.h"
#include "mi_video_type.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _OsdFontSize_e
{
    FONT_SIZE_32,
    FONT_SIZE_64,
    FONT_SIZE_24,
    FONT_SIZE_16
} OsdFontSize_e;

typedef enum
{
    FB_PIXEL_ALPHA = 0,
    FB_CONST_ALPHA = 1,
} FbAlphaType_e;

typedef struct _FbAlphaConfig_t
{
    U8 enable;
    FbAlphaType_e alphaType;
    U8 alpha;
} FbAlphaConfig_t;

typedef struct
{
    U8 u8B;
    U8 u8G;
    U8 u8R;
    U8 u8A;
} OsdPaletteEntry_t;

typedef struct _OsdPalette_t
{
    OsdPaletteEntry_t entry[256];
} OsdPalette_t;

typedef struct OsdInvertColor_s
{
    U32 nLumThresh;
    BOOL bInvColEn;
} OsdInvertColor_t;

typedef struct yuvWidgetAttr_s
{
    void *buf;
    U32 bufSize;
    Point_t *pPoint;
    U32 width;
    U32 height;
    BOOL bRle;
    BOOL bOutline;
} yuvWidgetAttr_t;

typedef struct textWidgetAttr_s
{
    char *string;
    Point_t *pPoint;
    OsdFontSize_e size;
    Color_t *pfColor;
    Color_t *pbColor;
    U32 space;
    BOOL bHard;
    BOOL bRle;
    BOOL bOutline;
} textWidgetAttr_t;

MI_RET MI_OSD_CreateTextWidget(MI_HANDLE *pHandle, VI_CHN viChn, const char *string, Point_t *pPoint, OsdFontSize_e size, Color_t *pfColor, Color_t *pbColor, U32 space, BOOL bHard);

MI_RET MI_OSD_CreateYuvWidget(MI_HANDLE *pHandle, VI_CHN viChn, void *buf, U32 bufSize, Point_t *pPoint, U32 width, U32 height);

MI_RET MI_OSD_CreateYuvWidgetEx(MI_HANDLE *pHandle, VI_CHN viChn, yuvWidgetAttr_t *pAttr);

MI_RET MI_OSD_CreateRectWidget(MI_HANDLE *pHandle, VI_CHN viChn, Rect_t *pRect, Color_t *pColor, BOOL bFill);

MI_RET MI_OSD_CreateRectWidgetEx(MI_HANDLE *pHandle, VI_CHN viChn, Rect_t *pRect, Color_t *pColor, BOOL bFill, BOOL bHard);

MI_RET MI_OSD_CreateBitmapWidgetFromFile(MI_HANDLE *pHandle, VI_CHN viChn, const char *path, Point_t *pPoint, Rect_t *pRoi);

MI_RET MI_OSD_CreateBitmapWidget(MI_HANDLE *pHandle, VI_CHN viChn, ImageData_t *imageData, Point_t *pPoint, Rect_t *pRoi);

MI_RET MI_OSD_UpdateTextWidget(MI_HANDLE handle, S8 *string, Point_t *pPoint, OsdFontSize_e size, Color_t *pfColor, Color_t *pbColor, U32 space);

MI_RET MI_OSD_UpdateYuvWidget(MI_HANDLE handle, void *buf, U32 bufSize, Point_t *pPoint, U32 width, U32 height);

MI_RET MI_OSD_UpdateRectWidget(MI_HANDLE handle, Rect_t *pRect, Color_t *pColor, BOOL bFill);

MI_RET MI_OSD_UpdateBitmapWidgetFromFile(MI_HANDLE handle, const char *path, Point_t *pPoint, Rect_t *pRoi);

MI_RET MI_OSD_UpdateBitmapWidget(MI_HANDLE handle, ImageData_t *pImageData, Point_t *pPoint, Rect_t *pRoi);

MI_RET MI_OSD_DestroyWidget(MI_HANDLE handle);

MI_RET MI_OSD_SetWidgetVisible(MI_HANDLE handle, BOOL visible);

MI_RET MI_OSD_SetAlphaConfig(VI_CHN viChn, FbAlphaConfig_t *alphaConfig);

MI_RET MI_OSD_GetAlphaConfig(VI_CHN viChn, FbAlphaConfig_t *alphaConfig);

MI_RET MI_OSD_SetColorKeyConfig(VI_CHN viChn, U8 index);

MI_RET MI_OSD_GetColorKeyConfig(VI_CHN viChn, U8 *index);

MI_RET MI_OSD_SetPalette(VI_CHN viChn, OsdPalette_t *palette);

MI_RET MI_OSD_GetPalette(VI_CHN viChn, OsdPalette_t *palette);

MI_RET MI_OSD_SetInvertColor(VI_CHN viChn, OsdInvertColor_t *invertColor);

MI_RET MI_OSD_GetInvertColor(VI_CHN viChn, OsdInvertColor_t *invertColor);

MI_RET MI_OSD_SetCanvasSize(VI_CHN ViChn, U32 nWidth, U32 Height);

MI_RET MI_OSD_UpdateCanvas(VI_CHN ViChn);

#ifdef __cplusplus
}
#endif

#endif
