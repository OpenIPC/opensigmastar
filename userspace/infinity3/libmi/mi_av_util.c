#include "mi_av_priv.h"
#include "mi_os.h"

typedef struct _Fps_Limit_t
{
    U32 size;
    U32 maxFps;
} Fps_Limit_t;

Fps_Limit_t g_313eFps[4] = {
    { 704 * 576, 30 },
    { 1280 * 960, 30 },
    { 1760 * 1088, 30 },
    { 1920 * 1088, 25 },
};

static U32 g_maxFps;

OMX_COLOR_FORMATTYPE _MI_ColorFormatToOmx(PixelFormat_e format)
{
    OMX_COLOR_FORMATTYPE colorFormat;

    switch (format)
    {
    case COLOR_FormatYCbYCr:
        colorFormat = OMX_COLOR_FormatYCbYCr;
        break;
    case COLOR_FormatYUV420SemiPlanar:
        colorFormat = OMX_COLOR_FormatYUV420SemiPlanar;
        break;
    case COLOR_FormatYUV420Planar:
        colorFormat = OMX_COLOR_FormatYUV420Planar;
        break;
    case COLOR_FormatMstarSensor16bitRaw:
        colorFormat = OMX_COLOR_FormatMstarSensor16bitRaw;
        break;
    case COLOR_FormatMstarSensor16bitYC:
        colorFormat = OMX_COLOR_FormatMstarSensor16bitYC;
        break;
    default:
        colorFormat = OMX_COLOR_FormatYCbYCr;
        break;
    }
    return colorFormat;
}

U32 _MI_LimitFrameRate(U32 width, U32 height, U32 frameRate)
{
    U32 fps = frameRate;
    S32 eSourceType;

    if (g_maxFps == 0)
    {
        eSourceType = _MI_OS_GetProp_S32("mi.vi.src", 0);
        if (eSourceType == 2)
            g_maxFps = 25;
        else
            g_maxFps = 240;
    }
    return fps;
}
