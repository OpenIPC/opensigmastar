#ifndef _APIGFX_H_
#define _APIGFX_H_

#include "mhal_common.h"

#define GFXDRAW_FLAG_DEFAULT 0
#define GFXDRAW_FLAG_SCALE   1

typedef MS_U64 MS_PHY;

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
    CK_OP_EQUAL = 0,
    CK_OP_NOT_EQUAL = 1,
    AK_OP_EQUAL = 2,
    AK_OP_NOT_EQUAL = 3,
    ACK_OP_EQUAL = 4,
    ACK_OP_NOT_EQUAL = 5,
} GFX_ColorKeyMode;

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
} __attribute__((packed)) GFX_Point;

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
    MS_U16 x;
    MS_U16 y;
    MS_U16 width;
    MS_U16 height;
} GFX_Block;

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
} GFX_RectFillInfo;

typedef enum
{
    GEROTATE_0 = 0,
    GEROTATE_90 = 1,
    GEROTATE_180 = 2,
    GEROTATE_270 = 3,
} GFX_RotateAngle;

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
} GFX_DrawLineInfo;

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

typedef GFX_BufferInfo *PGFX_BufferInfo;

void MApi_GFX_Init(GFX_Config *geConfig);

GFX_Result MApi_GFX_RectFill(GFX_RectFillInfo *pfillblock);

GFX_Result MApi_GFX_DrawLine(GFX_DrawLineInfo *pline);

GFX_Result MApi_GFX_SetPaletteOpt(GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd);

GFX_Result MApi_GFX_SetAlpha_ARGB1555(MS_U8 coef);

GFX_Result MApi_GFX_SetAlphaThr_ARGB1555(MS_U8 threshold);

GFX_Result MApi_GFX_SetScallingCoeff(MS_U16 u16ScallingCoeff);

GFX_Result MApi_GFX_SetNearestMode(MS_BOOL enable);

GFX_Result MApi_GFX_SetSrcBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte);

GFX_Result MApi_GFX_SetDstBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte);

GFX_Result MApi_GFX_SetSrcColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);

GFX_Result MApi_GFX_SetDstColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);

GFX_Result MApi_GFX_EnableAlphaBlending(MS_BOOL enable);

GFX_Result MApi_GFX_EnableDFBBlending(MS_BOOL enable);

GFX_Result MApi_GFX_SetDFBBldFlags(MS_U16 u16DFBBldFlags);

GFX_Result MApi_GFX_SetDFBBldOP(GFX_DFBBldOP gfxSrcBldOP, GFX_DFBBldOP gfxDstBldOP);

GFX_Result MApi_GFX_SetDFBBldConstColor(GFX_RgbColor gfxRgbColor);

GFX_Result MApi_GFX_BitBlt(GFX_DrawRect *drawbuf, MS_U32 drawflag);

GFX_Result MApi_GFX_SetClip(GFX_Point *v0, GFX_Point *v1);

GFX_Result MApi_GFX_SetMirror(MS_BOOL isMirrorX, MS_BOOL isMirrorY);

GFX_Result MApi_GFX_SetRotate(GFX_RotateAngle angle);

GFX_Result MApi_GFX_WaitForTAGID(MS_U16 tagID);
GFX_Result MApi_GFX_GetTAGID(MS_U16 *tagID);

MS_U16 MApi_GFX_SetNextTAGID(void);

GFX_Result MApi_GFX_EnableVCmdQueue(MS_U16 blEnable);

GFX_Result MApi_GFX_SetVCmdBuffer(MS_PHY PhyAddr, GFX_VcmqBufSize enBufSize);

GFX_Result MApi_GFX_BeginDraw(void);

GFX_Result MApi_GFX_EndDraw(void);

GFX_Result MApi_GE_EnableInterrupt(void);

GFX_Result MApi_GE_DisableInterrupt(void);

GFX_Result MApi_GE_ClearInterrupt(void);

MS_BOOL MApi_GE_TagIsFinish(MS_U16 tagID);

MS_BOOL MApi_GE_SupportInterrupt(void);

GFX_Result MAPI_GE_GetIrqNum(MS_U32 *u32IrqId);

#endif
