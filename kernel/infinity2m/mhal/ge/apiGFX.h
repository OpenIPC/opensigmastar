#ifndef _APIGFX_H_
#define _APIGFX_H_

#include "mhal_common.h"

typedef enum
{
    GFX_FAIL = 0,
    GFX_SUCCESS = 1,
    GFX_NON_ALIGN_ADDRESS = 2,
    GFX_NON_ALIGN_PITCH = 3,
    GFX_INVALID_PARAMETERS = 4,
    GFX_DRV_NOT_SUPPORT = 5,
    GFX_DRV_FAIL_FORMAT = 6,
    GFX_DRV_FAIL_BLTADDR = 7,
    GFX_DRV_FAIL_OVERLAP = 8,
    GFX_DRV_FAIL_STRETCH = 9,
    GFX_DRV_FAIL_ITALIC = 10,
    GFX_DRV_FAIL_LOCKED = 11,
    GFX_DRV_NOT_DRAW = 12,
    GFX_DRV_NO_DEPENDENT = 13,
    GFX_DRV_CTXMAG_FAIL = 14,
    GFX_INVALID_INTENSITY_ID = 256,
    GFX_INVALID_BUFF_INFO = 257,
    GFX_INVALID_FONT_HANDLE = 258,
    GFX_INVALID_BMP_HANDLE = 259,
    GFX_INIT_FAIL = 260,
} GFX_Result;

typedef enum
{
    ROP2_OP_ZERO = 0,
    ROP2_OP_NOT_PS_OR_PD = 1,
    ROP2_OP_NS_AND_PD = 2,
    ROP2_OP_NS = 3,
    ROP2_OP_PS_AND_ND = 4,
    ROP2_OP_ND = 5,
    ROP2_OP_PS_XOR_PD = 6,
    ROP2_OP_NOT_PS_AND_PD = 7,
    ROP2_OP_PS_AND_PD = 8,
    ROP2_OP_NOT_PS_XOR_PD = 9,
    ROP2_OP_PD = 10,
    ROP2_OP_NS_OR_PD = 11,
    ROP2_OP_PS = 12,
    ROP2_OP_PS_OR_ND = 13,
    ROP2_OP_PD_OR_PS = 14,
    ROP2_OP_ONE = 15,
} GFX_ROP2_Op;

typedef enum
{
    CK_OP_EQUAL = 0,
    CK_OP_NOT_EQUAL = 1,
    AK_OP_EQUAL = 2,
    AK_OP_NOT_EQUAL = 3,
    ACK_OP_EQUAL = 4,
    ACK_OP_NOT_EQUAL = 5,
} GFX_ColorKeyMode;

typedef enum
{
    COEF_ONE = 0,
    COEF_CONST = 1,
    COEF_ASRC = 2,
    COEF_ADST = 3,
    COEF_ZERO = 4,
    COEF_1_CONST = 5,
    COEF_1_ASRC = 6,
    COEF_1_ADST = 7,
    COEF_ROP8_ALPHA = 8,
    COEF_ROP8_SRCOVER = 9,
    COEF_ROP8_DSTOVER = 10,
    COEF_CONST_SRC = 11,
    COEF_1_CONST_SRC = 12,
    COEF_SRC_ATOP_DST = 13,
    COEF_DST_ATOP_SRC = 14,
    COEF_SRC_XOR_DST = 15,
} GFX_BlendCoef;

typedef enum
{
    ABL_FROM_CONST = 0,
    ABL_FROM_ASRC = 1,
    ABL_FROM_ADST = 2,
    ABL_FROM_ROP8_SRC = 3,
    ABL_FROM_ROP8_IN = 4,
    ABL_FROM_ROP8_DSTOUT = 5,
    ABL_FROM_ROP8_SRCOUT = 6,
    ABL_FROM_ROP8_OVER = 7,
    ABL_FROM_ROP8_INV_CONST = 8,
    ABL_FROM_ROP8_INV_ASRC = 9,
    ABL_FROM_ROP8_INV_ADST = 10,
    ABL_FROM_ROP8_SRC_ATOP_DST = 11,
    ABL_FROM_ROP8_DST_ATOP_SRC = 12,
    ABL_FROM_ROP8_SRC_XOR_DST = 13,
    ABL_FROM_ROP8_INV_SRC_ATOP_DST = 14,
    ABL_FROM_ROP8_INV_DST_ATOP_SRC = 15,
} GFX_AlphaSrcFrom;

typedef enum
{
    GFX_ACMP_OP_MAX = 0,
    GFX_GE_ACMP_OP_MIN = 1,
} GFX_ACmpOp;

typedef enum
{
    GFX_FMT_I1 = 0,
    GFX_FMT_I2 = 1,
    GFX_FMT_I4 = 2,
    GFX_FMT_I8 = 4,
    GFX_FMT_FABAFGBG2266 = 6,
    GFX_FMT_1ABFGBG12355 = 7,
    GFX_FMT_RGB565 = 8,
    GFX_FMT_ARGB1555 = 9,
    GFX_FMT_ARGB4444 = 10,
    GFX_FMT_ARGB1555_DST = 12,
    GFX_FMT_YUV422 = 14,
    GFX_FMT_ARGB8888 = 15,
    GFX_FMT_RGBA5551 = 16,
    GFX_FMT_RGBA4444 = 17,
    GFX_FMT_BGRA5551 = 18,
    GFX_FMT_ABGR1555 = 19,
    GFX_FMT_ABGR4444 = 20,
    GFX_FMT_BGRA4444 = 21,
    GFX_FMT_BGR565 = 22,
    GFX_FMT_RGBA8888 = 29,
    GFX_FMT_BGRA8888 = 30,
    GFX_FMT_ABGR8888 = 31,
    GFX_FMT_AYUV8888 = 32,
    GFX_FMT_GENERIC = 65535,
} GFX_Buffer_Format;

typedef enum
{
    GFX_YUV_RGB2YUV_PC = 0,
    GFX_YUV_RGB2YUV_255 = 1,
} GFX_YUV_Rgb2Yuv;

typedef enum
{
    GFX_YUV_OUT_255 = 0,
    GFX_YUV_OUT_PC = 1,
} GFX_YUV_OutRange;

typedef enum
{
    GFX_YUV_IN_255 = 0,
    GFX_YUV_IN_127 = 1,
} GFX_YUV_InRange;

typedef enum
{
    GFX_YUV_YVYU = 0,
    GFX_YUV_YUYV = 1,
    GFX_YUV_VYUY = 2,
    GFX_YUV_UYVY = 3,
} GFX_YUV_422;

typedef enum
{
    GFX_VCMD_4K = 0,
    GFX_VCMD_8K = 1,
    GFX_VCMD_16K = 2,
    GFX_VCMD_32K = 3,
    GFX_VCMD_64K = 4,
    GFX_VCMD_128K = 5,
    GFX_VCMD_256K = 6,
    GFX_VCMD_512K = 7,
    GFX_VCMD_1024K = 8,
} GFX_VcmqBufSize;

typedef struct
{
    MS_U8 b;
    MS_U8 g;
    MS_U8 r;
    MS_U8 a;
} GFX_RgbColor;

typedef struct
{
    GFX_RgbColor color_s;
    GFX_RgbColor color_e;
} GFX_ColorRange;

typedef struct
{
    MS_U16 x;
    MS_U16 y;
} GFX_Point;

typedef struct
{
    MS_U8 background;
    MS_U8 foreground;
    union
    {
        MS_U16 ctrl_flag;
        struct
        {
            MS_U16 Blink : 3;
            MS_U16 Alpha : 2;
            MS_U16 blink_en : 1;
            MS_U16 reserved1 : 10;
        } Bits;
        struct
        {
            MS_U16 BlinkAlpha : 4;
            MS_U16 Alpha : 2;
            MS_U16 Blink : 3;
            MS_U16 reserved : 7;
        } Bits2;
        struct
        {
            MS_U16 Fa : 2;
            MS_U16 Ba : 2;
            MS_U16 reserved : 12;
        } Bits3;
    };
} GFX_BlinkData;

typedef struct
{
    GFX_BlinkData blink_data_s;
    GFX_BlinkData blink_data_e;
} GFX_BlinkDataRange;

typedef struct
{
    MS_U16 x1;
    MS_U16 y1;
    MS_U16 x2;
    MS_U16 y2;
    GFX_Buffer_Format fmt;
    union
    {
        GFX_ColorRange colorRange;
        GFX_BlinkDataRange blkDataRange;
    };
    MS_U32 width;
    MS_U32 flag;
} __attribute__((packed)) GFX_DrawLineInfo;

typedef struct
{
    MS_U16 x;
    MS_U16 y;
    MS_U16 width;
    MS_U16 height;
} __attribute__((packed)) GFX_Block;

typedef struct
{
    MS_U16 u16X0;
    MS_U16 u16Y0;
    MS_U16 u16X1;
    MS_U16 u16Y1;
    MS_U16 u16DeltaTop;
    MS_U16 u16DeltaBottom;
} GFX_Trapezoid;

typedef struct
{
    union
    {
        GFX_Block dstBlock;
        GFX_Trapezoid dstTrapezoidBlk;
    };
    GFX_Buffer_Format fmt;
    union
    {
        GFX_ColorRange colorRange;
        GFX_BlinkDataRange blkDataRange;
    };
    MS_U32 flag;
} __attribute__((packed)) GFX_RectFillInfo;

typedef struct
{
    GFX_Block dstBlock;
    GFX_Buffer_Format fmt;
    union
    {
        GFX_RgbColor color;
        GFX_BlinkData blink_data;
    };
    MS_U32 u32LineWidth;
} GFX_OvalFillInfo;

typedef struct
{
    int x0;
    int y0;
    int x1;
    int y1;
    int x2;
    int y2;
} GFX_Triangle;

typedef struct
{
    GFX_Triangle tri;
    GFX_Block clip_box;
    GFX_Buffer_Format fmt;
    union
    {
        GFX_ColorRange colorRange;
        GFX_BlinkDataRange blkDataRange;
    };
    MS_U32 flag;
} __attribute__((packed)) GFX_TriFillInfo;

typedef struct
{
    int x;
    int w;
} Span;

typedef struct
{
    int y;
    Span *spans;
    int num_spans;
} GFX_Span;

typedef struct
{
    GFX_Span span;
    GFX_Block clip_box;
    GFX_Buffer_Format fmt;
    union
    {
        GFX_ColorRange colorRange;
        GFX_BlinkDataRange blkDataRange;
    };
    MS_U32 flag;
} __attribute__((packed)) GFX_SpanFillInfo;

typedef struct
{
    MS_S8 s8Xoffset;
    MS_S8 s8Yoffset;
} GFX_GlyphOverlapInfo;

typedef struct
{
    MS_U8 u8X0;
    MS_U8 u8Width;
    MS_U16 u16Index;
    GFX_GlyphOverlapInfo overlap_info;
} GFX_GlyphDispInfo;

typedef struct
{
    MS_U32 flag;
    GFX_Block dstblk;
    MS_U16 dis;
    MS_U16 gap;
    GFX_GlyphDispInfo *pGlyphDispInfo;
    union
    {
        MS_U32 u32data;
        GFX_RgbColor color;
        GFX_BlinkData blink_data;
    };
} GFX_TextOutInfo;

typedef enum
{
    GFX_WP_IN_RANGE = 0,
    GFX_WP_OUT_RANGE = 1,
    GFX_WP_DISABLE = 255,
} GFX_WPType;

typedef struct
{
    MS_U8 u8X0;
    MS_U8 u8Width;
    MS_U8 u8Y0;
    MS_U8 u8Height;
} GFX_GlyphBbox;

typedef struct
{
    MS_BOOL bScale;
    MS_U16 x;
    MS_U16 y;
    MS_U16 width;
    MS_U16 height;
} __attribute__((packed)) GFX_DrawBmpInfo;

typedef enum
{
    GEROTATE_0 = 0,
    GEROTATE_90 = 1,
    GEROTATE_180 = 2,
    GEROTATE_270 = 3,
} GFX_RotateAngle;

typedef struct
{
    MS_PHY addr;
    MS_U32 width;
    MS_U32 pitch;
    MS_U32 height;
    MS_U32 Hoffset;
    MS_U32 Voffset;
    GFX_Buffer_Format fmt;
} GFX_CharInfo;

typedef struct
{
    MS_PHY addr;
    MS_U32 len;
    MS_BOOL inUsed;
    MS_U32 width;
    MS_U32 pitch;
    MS_U32 height;
    MS_U32 offset;
    GFX_GlyphBbox *pBBox;
    GFX_Buffer_Format fmt;
} GFX_FontInfo;

typedef struct
{
    MS_PHY addr;
    MS_U32 len;
    MS_BOOL inUsed;
    MS_U32 width;
    MS_U32 pitch;
    MS_U32 height;
    GFX_Buffer_Format fmt;
} GFX_BitmapInfo;

typedef struct
{
    GFX_Block srcblk;
    union
    {
        GFX_Trapezoid dsttrapeblk;
        GFX_Block dstblk;
    };
} GFX_DrawRect;

typedef struct
{
    GFX_Block srcblk0;
    GFX_Block srcblk1;
    GFX_Block dstblk;
} __attribute__((packed)) GFX_DrawTwoSourceRect;

typedef struct
{
    MS_U32 u32DeltaX;
    MS_U32 u32DeltaY;
    MS_U32 u32InitDelatX;
    MS_U32 u32InitDelatY;
} __attribute__((packed)) GFX_ScaleInfo;

typedef struct
{
    MS_PHY u32Addr;
    MS_U32 u32Width;
    MS_U32 u32Height;
    MS_U32 u32Pitch;
    GFX_Buffer_Format u32ColorFmt;
} __attribute__((packed)) GFX_BufferInfo;

typedef struct
{
    MS_U8 u8Miu;
    MS_U8 u8Dither;
    MS_U32 u32VCmdQSize;
    MS_PHY u32VCmdQAddr;
    MS_BOOL bIsHK;
    MS_BOOL bIsCompt;
} __attribute__((packed)) GFX_Config;

typedef struct
{
    MS_U8 verctrl[32];
    MS_U8 gedump[256];
    MS_U32 semstaus;
} GFX_DbgInfo;

typedef GFX_BufferInfo *PGFX_BufferInfo;

typedef union
{
    struct
    {
        MS_U8 u8A;
        MS_U8 u8R;
        MS_U8 u8G;
        MS_U8 u8B;
    } RGB;
    MS_U8 u8Data[4];
} GFX_PaletteEntry;

typedef enum
{
    GFX_DONOTHING = 0,
    GFX_NEAREST = 1,
    GFX_REPLACE_KEY_2_CUS = 2,
} GFX_StretchCKType;

typedef enum
{
    GFX_DFB_BLD_OP_ZERO = 0,
    GFX_DFB_BLD_OP_ONE = 1,
    GFX_DFB_BLD_OP_SRCCOLOR = 2,
    GFX_DFB_BLD_OP_INVSRCCOLOR = 3,
    GFX_DFB_BLD_OP_SRCALPHA = 4,
    GFX_DFB_BLD_OP_INVSRCALPHA = 5,
    GFX_DFB_BLD_OP_DESTALPHA = 6,
    GFX_DFB_BLD_OP_INVDESTALPHA = 7,
    GFX_DFB_BLD_OP_DESTCOLOR = 8,
    GFX_DFB_BLD_OP_INVDESTCOLOR = 9,
    GFX_DFB_BLD_OP_SRCALPHASAT = 10,
} GFX_DFBBldOP;

typedef enum
{
    E_GFX_BUF_DST = 0,
    E_GFX_BUF_SRC = 1,
} EN_GFX_BUF_TYPE;

typedef enum
{
    E_GFX_FMT_CAP_NONE = 0,
    E_GFX_FMT_CAP_MULTI_PIXEL = 1,
} EN_GFX_FMT_CAPS_TYPE;

typedef enum
{
    E_GFX_CONFIG_BURST_MIU_LENGTH = 0,
} EN_GFX_CONFIG_TYPE;

typedef enum
{
    E_GFX_CONFIG_INIT = 0,
} EN_GFX_CONFIG_INIT;

typedef struct
{
    MS_BOOL bEnable;
    MS_U32 u32BurstLen;
} GFX_Set_BurstMiuLen;

typedef struct
{
    GFX_Buffer_Format u32ColorFmt;
    EN_GFX_BUF_TYPE eBufferType;
    EN_GFX_FMT_CAPS_TYPE eFmtCapsType;
    MS_U8 u8BaseAlign;
    MS_U8 u8PitchAlign;
} __attribute__((packed)) GFX_FmtAlignCapsInfo;

typedef enum
{
    E_GFX_CAP_MULTI_PIXEL = 0,
    E_GFX_CAP_BLT_DOWN_SCALE = 1,
    E_GFX_CAP_DFB_BLENDING = 2,
    E_GFX_CAP_ALIGN = 3,
    E_GFX_CAP_TLB = 4,
} EN_GFX_CAPS;

typedef struct
{
    MS_U16 WordUnit;
    MS_BOOL bSupportMultiPixel;
} __attribute__((packed)) GFX_CapMultiPixelInfo;

typedef struct
{
    MS_U8 u8RangeMax;
    MS_U8 u8RangeMin;
    MS_U8 u8ContinuousRangeMin;
    MS_BOOL bFullRangeSupport;
} GFX_BLT_DownScaleInfo;

typedef enum
{
    E_GFX_TLB_NONE = 0,
    E_GFX_TLB_SRC = 1,
    E_GFX_TLB_DST = 2,
    E_GFX_TLB_SRC_DST = 3,
} EN_GFX_TLB_Mode;

#endif
