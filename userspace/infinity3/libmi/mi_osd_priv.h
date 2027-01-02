#ifndef _MI_OSD_PRIV_H_
#define _MI_OSD_PRIV_H_

#include "mi_common.h"
#include "mi_osd.h"
#include "mi_util_list.h"
#include "mi_video_type.h"
#include "tsemaphore.h"
#include "queue.h"
#include "OMX_Core.h"
#include "omx_gop.h"

typedef struct MI_GOP_INFO_s
{
    U8 *addr;
    U32 width;
    U32 height;
    U32 stride;
    U8 *clut_ptr;
    U8 colorkey_index;
    OMX_GOP_FB_INFO *pFrameBufferInfo;
    BOOL bInvertColor;
} MI_GOP_INFO_t;

typedef struct YuvRunData_s
{
    U32 *yuv_y_run_start;
    U32 *yuv_y_run_len;
    U32 *yuv_y_run_num;
    U32 *yuv_uv_run_start;
    U32 *yuv_uv_run_len;
    U32 *yuv_uv_run_num;
    U32 yuv_size;
} YuvRunData_t;

typedef unsigned short RGBA4444;
void Argb2Yuv(Color_t *pRgbColor, YUVColor_t *pYuvColor);
MI_RET MI_BmpReadFromMem(U8 *buffer, ImageData_t *pBmp);
MI_RET MI_Bmp2RGB4444(RGBA4444 *dstData, U8 *srcData, U32 srcWidth, U32 srcHeight, PixelFormat_e fmt);
MI_RET MI_Font_DrawText(ImageData_t *pImage, const S8 *pStr, U32 idx_start, OsdFontSize_e eFontSize, U32 nSpace, Color_t *pfColor, Color_t *pbColor, BOOL bOutline);
U32 MI_Font_Strlen(const S8 *phzstr);
U32 MI_Font_Strcmp(S8 *pStr1, S8 *pStr2);
MI_RET MI_Font_Uninit();
MI_RET _MI_OSD_Init();
MI_RET _MI_OSD_Deinit();
void _MI_YuvDilate(U8 *pYbuffer, U16 *pUvbuffer, U32 stride, U32 width, U32 height, YUVColor_t *pYuvColor);
void _MI_YuvGetColor(ImageData_t *pImageData, YUVColor_t *pYuvColor);
U16 _MI_BmpGetColor(ImageData_t *pImageData);
void _MI_YuvGenRLE(ImageData_t *pImageData, YuvRunData_t *pYuvRunData);
U32 _MI_GetPixelBitCount(PixelFormat_e pixelConfig);
void _MI_BmpDilate(U16 *pbuffer, U32 width, U32 height, U32 stride, U16 rgbColor);
MI_RET _MI_OSD_BeforeChangeCanvasSize(S32 viChn, U32 nWidth, U32 nHeight, BOOL *pResetSize);
MI_RET _MI_OSD_AfterChangeCanvasSize(S32 viChn, U32 nWidth, U32 nHeight, BOOL bResetSize);
typedef enum
{
    OSD_WIDGET_YUV = 0,
    OSD_WIDGET_BITMAP = 1,
    OSD_WIDGET_RECT = 2,
    OSD_WIDGET_TEXT = 3,
} MI_OSD_WIDGET_TYPE_e;

struct OsdWidget_t
{
    struct list_head list;
    MI_OSD_WIDGET_TYPE_e type;
    S32 viChn;
    BOOL bHard;
    BOOL visible;
};

typedef struct OsdWidget_t OsdWidget_t;

struct OsdYuvWidget_t
{
    struct list_head list;
    MI_OSD_WIDGET_TYPE_e type;
    S32 viChn;
    BOOL bHard;
    BOOL visible;
    Point_t point;
    ImageData_t imageData;
    YuvRunData_t yuvRunData;
};

typedef struct OsdYuvWidget_t OsdYuvWidget_t;

struct OsdBitmapWidget_t
{
    struct list_head list;
    MI_OSD_WIDGET_TYPE_e type;
    S32 viChn;
    BOOL bHard;
    BOOL visible;
    Point_t point;
    Rect_t roi;
    ImageData_t imageData;
};

typedef struct OsdBitmapWidget_t OsdBitmapWidget_t;

struct OsdTextWidget_t
{
    struct list_head list;
    MI_OSD_WIDGET_TYPE_e type;
    S32 viChn;
    BOOL bHard;
    BOOL visible;
    S8 *string;
    Point_t point;
    OsdFontSize_e size;
    Color_t fColor;
    Color_t bColor;
    U32 space;
    BOOL bOutline;
    ImageData_t imageData;
    YuvRunData_t yuvRunData;
};

typedef struct OsdTextWidget_t OsdTextWidget_t;

struct OsdRectWidget_t
{
    struct list_head list;
    MI_OSD_WIDGET_TYPE_e type;
    S32 viChn;
    BOOL bHard;
    BOOL visible;
    Rect_t rect;
    Color_t argbColor;
    YUVColor_t yuvColor;
    BOOL bFill;
    S32 idx;
};

extern struct OsdRectWidget_t OsdRectWidget_t;

#endif
