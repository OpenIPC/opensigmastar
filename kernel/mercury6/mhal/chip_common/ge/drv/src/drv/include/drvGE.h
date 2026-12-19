#ifndef _CHIP_COMMON_GE_DRV_SRC_DRV_INCLUDE_DRVGE_H_
#define _CHIP_COMMON_GE_DRV_SRC_DRV_INCLUDE_DRVGE_H_

#include "../../../../../common/mhal_common.h"
#include "../../../pub/MsDevice.h"
#include "int-ll64.h"

extern void *g_pGFXResource[2];

typedef struct
{
    MS_U8 u8RangeMax;
    MS_U8 u8RangeMin;
    MS_U8 u8ContinuousRangeMin;
    MS_BOOL bFullRangeSupport;
    MS_U8 u8ShiftRangeMax;
    MS_U8 u8ShiftRangeMin;
    MS_U8 u8ShiftContinuousRangeMin;
} GE_BLT_DownScaleCaps;

typedef struct
{
    MS_U16 WordUnit;
    MS_BOOL bSupportFourePixelMode;
    MS_BOOL bFourPixelModeStable;
    MS_BOOL bSupportMultiPixel;
    MS_BOOL bSupportSpiltMode;
    MS_BOOL bSupportTLBMode;
    MS_BOOL bSupportTwoSourceBitbltMode;
    GE_BLT_DownScaleCaps BltDownScaleCaps;
    MS_U16 MIUSupportMaxNUM;
} GE_CHIP_PROPERTY;

typedef enum
{
    E_GE_FAIL = 0,
    E_GE_OK = 1,
    E_GE_FAIL_ADDR = 2,
    E_GE_FAIL_PITCH = 3,
    E_GE_FAIL_PARAM = 4,
    E_GE_NOT_SUPPORT = 5,
    E_GE_FAIL_FORMAT = 6,
    E_GE_FAIL_BLTADDR = 7,
    E_GE_FAIL_OVERLAP = 8,
    E_GE_FAIL_STRETCH = 9,
    E_GE_FAIL_ITALIC = 10,
    E_GE_FAIL_LOCKED = 11,
    E_GE_NOT_DRAW = 12,
    E_GE_NO_DEPENDENT = 13,
    E_GE_CTXMAG_FAIL = 14,
    E_GE_LAST_RESULT = 15,
} GE_Result;

typedef struct
{
    MS_U8 u8Miu;
    MS_U8 u8Dither;
    MS_U32 u32VCmdQSize;
    MS_PHY PhyVCmdQAddr;
    MS_BOOL bIsHK;
    MS_BOOL bIsCompt;
} GE_Config;

typedef enum
{
    E_GE_FLAG_LINE_CONSTANT = 0,
    E_GE_FLAG_LINE_GRADIENT = 1,
    E_GE_FLAG_RECT_GRADIENT_X = 2,
    E_GE_FLAG_RECT_GRADIENT_Y = 4,
    E_GE_FLAG_TRAPEZOID_GRADIENT_X = 16,
    E_GE_FLAG_TRAPEZOID_GRADIENT_Y = 32,
    E_GE_FLAG_TRAPEZOID_X = 64,
    E_GE_FLAG_TRAPEZOID_Y = 128,
    E_GE_FLAG_BLT_OVERLAP = 256,
    E_GE_FLAG_BLT_STRETCH = 512,
    E_GE_FLAG_BLT_ITALIC = 1024,
    E_GE_FLAG_BLT_MIRROR_H = 4096,
    E_GE_FLAG_BLT_MIRROR_V = 8192,
    E_GE_FLAG_BLT_DST_MIRROR_H = 16384,
    E_GE_FLAG_BLT_DST_MIRROR_V = 32768,
    E_GE_FLAG_BLT_ROTATE_90 = 65536,
    E_GE_FLAG_BLT_ROTATE_180 = 131072,
    E_GE_FLAG_BLT_ROTATE_270 = 196608,
    E_GE_FLAG_STRETCH_NEAREST = 1048576,
    E_GE_FLAG_BUF_TILE = 16777216,
    E_GE_FLAG_BYPASS_STBCOEF = 33554432,
} GE_Flag;

typedef enum
{
    E_GE_FMT_I1 = 0,
    E_GE_FMT_I2 = 1,
    E_GE_FMT_I4 = 2,
    E_GE_FMT_I8 = 4,
    E_GE_FMT_FaBaFgBg2266 = 6,
    E_GE_FMT_1ABFgBg12355 = 7,
    E_GE_FMT_RGB565 = 8,
    E_GE_FMT_ARGB1555 = 9,
    E_GE_FMT_ARGB4444 = 10,
    E_GE_FMT_ARGB1555_DST = 12,
    E_GE_FMT_YUV422 = 14,
    E_GE_FMT_ARGB8888 = 15,
    E_GE_FMT_RGBA5551 = 16,
    E_GE_FMT_RGBA4444 = 17,
    E_GE_FMT_ABGR8888 = 31,
    E_GE_FMT_BGRA5551 = 18,
    E_GE_FMT_ABGR1555 = 19,
    E_GE_FMT_ABGR4444 = 20,
    E_GE_FMT_BGRA4444 = 21,
    E_GE_FMT_BGR565 = 22,
    E_GE_FMT_RGBA8888 = 29,
    E_GE_FMT_BGRA8888 = 30,
    E_GE_FMT_GENERIC = 65535,
} GE_BufFmt;

typedef enum
{
    E_GE_TLB_NONE = 0,
    E_GE_TLB_SRC = 1,
    E_GE_TLB_DST = 2,
    E_GE_TLB_SRC_DST = 3,
} GE_TLB_Mode;

typedef enum
{
    E_GE_ACMP_OP_MAX = 0,
    E_GE_ACMP_OP_MIN = 1,
} GE_ACmpOp;

typedef enum
{
    E_GE_CK_EQ = 0,
    E_GE_CK_NE = 1,
    E_GE_ALPHA_EQ = 2,
    E_GE_ALPHA_NE = 3,
    E_GE_CAK_EQ = 4,
    E_GE_CAK_NE = 5,
} GE_CKOp;

typedef enum
{
    E_GE_ATEST_EQ = 0,
    E_GE_ATEST_NE = 1,
} GE_ATestOp;

typedef enum
{
    E_GE_ROP2_ZERO = 0,
    E_GE_ROP2_NOT_PS_OR_PD = 1,
    E_GE_ROP2_NS_AND_PD = 2,
    E_GE_ROP2_NS = 3,
    E_GE_ROP2_PS_AND_ND = 4,
    E_GE_ROP2_ND = 5,
    E_GE_ROP2_PS_XOR_PD = 6,
    E_GE_ROP2_NOT_PS_AND_PD = 7,
    E_GE_ROP2_PS_AND_PD = 8,
    E_GE_ROP2_NOT_PS_XOR_PD = 9,
    E_GE_ROP2_PD = 10,
    E_GE_ROP2_NS_OR_PD = 11,
    E_GE_ROP2_PS = 12,
    E_GE_ROP2_PS_OR_ND = 13,
    E_GE_ROP2_PD_OR_PS = 14,
    E_GE_ROP2_ONE = 15,
} GE_Rop2;

typedef enum
{
    E_GE_LINPAT_REP1 = 0,
    E_GE_LINPAT_REP2 = 1,
    E_GE_LINPAT_REP3 = 2,
    E_GE_LINPAT_REP4 = 3,
} GE_LinePatRep;

typedef enum
{
    E_GE_BLEND_ONE = 0,
    E_GE_BLEND_CONST = 1,
    E_GE_BLEND_ASRC = 2,
    E_GE_BLEND_ADST = 3,
    E_GE_BLEND_ROP8_ALPHA = 4,
    E_GE_BLEND_ROP8_SRCOVER = 5,
    E_GE_BLEND_ROP8_DSTOVER = 6,
    E_GE_BLEND_ALPHA_ADST = 7,
    E_GE_BLEND_ZERO = 8,
    E_GE_BLEND_CONST_INV = 9,
    E_GE_BLEND_ASRC_INV = 10,
    E_GE_BLEND_ADST_INV = 11,
    E_GE_BLEND_SRC_ATOP_DST = 12,
    E_GE_BLEND_DST_ATOP_SRC = 13,
    E_GE_BLEND_SRC_XOR_DST = 14,
    E_GE_BLEND_INV_CONST = 15,
} GE_BlendOp;

typedef enum
{
    E_GE_ALPHA_CONST = 0,
    E_GE_ALPHA_ASRC = 1,
    E_GE_ALPHA_ADST = 2,
    E_GE_ALPHA_ROP8_SRC = 3,
    E_GE_ALPHA_ROP8_IN = 4,
    E_GE_ALPHA_ROP8_DSTOUT = 5,
    E_GE_ALPHA_ROP8_SRCOUT = 6,
    E_GE_ALPHA_ROP8_OVER = 7,
    E_GE_ALPHA_ROP8_INV_CONST = 8,
    E_GE_ALPHA_ROP8_INV_ASRC = 9,
    E_GE_ALPHA_ROP8_INV_ADST = 10,
    E_GE_ALPHA_ROP8_SRC_ATOP_DST = 11,
    E_GE_ALPHA_ROP8_DST_ATOP_SRC = 12,
    E_GE_ALPHA_ROP8_SRC_XOR_DST = 13,
    E_GE_ALPHA_ROP8_INV_SRC_ATOP_DST = 14,
    E_GE_ALPHA_ROP8_INV_DST_ATOP_SRC = 15,
} GE_AlphaSrc;

typedef enum
{
    E_GE_VCMD_4K = 0,
    E_GE_VCMD_8K = 1,
    E_GE_VCMD_16K = 2,
    E_GE_VCMD_32K = 3,
    E_GE_VCMD_64K = 4,
    E_GE_VCMD_128K = 5,
    E_GE_VCMD_256K = 6,
    E_GE_VCMD_512K = 7,
    E_GE_VCMD_1024K = 8,
} GE_VcmqBufSize;

typedef enum
{
    E_GE_DFB_BLD_OP_ZERO = 0,
    E_GE_DFB_BLD_OP_ONE = 1,
    E_GE_DFB_BLD_OP_SRCCOLOR = 2,
    E_GE_DFB_BLD_OP_INVSRCCOLOR = 3,
    E_GE_DFB_BLD_OP_SRCALPHA = 4,
    E_GE_DFB_BLD_OP_INVSRCALPHA = 5,
    E_GE_DFB_BLD_OP_DESTALPHA = 6,
    E_GE_DFB_BLD_OP_INVDESTALPHA = 7,
    E_GE_DFB_BLD_OP_DESTCOLOR = 8,
    E_GE_DFB_BLD_OP_INVDESTCOLOR = 9,
    E_GE_DFB_BLD_OP_SRCALPHASAT = 10,
} GE_DFBBldOP;

typedef struct
{
    MS_U16 x;
    MS_U16 y;
} GE_Point;

typedef struct
{
    MS_U16 x;
    MS_U16 y;
    MS_U16 width;
    MS_U16 height;
} GE_Rect;

typedef struct
{
    MS_U16 u16X0;
    MS_U16 u16Y0;
    MS_U16 u16X1;
    MS_U16 u16Y1;
    MS_U16 u16DeltaTop;
    MS_U16 u16DeltaBottom;
} GE_Trapezoid;

typedef struct
{
    MS_U16 u16X0;
    MS_U16 u16Y0;
    MS_U16 u16X1;
    MS_U16 u16Y1;
    MS_U32 u32DeltaL;
    MS_U32 u32DeltaR;
} GE_Normalized_Trapezoid;

typedef struct
{
    union
    {
        GE_Rect dstblk;
        GE_Trapezoid dsttrapeblk;
    };
} GE_DstBitBltType;

typedef struct
{
    MS_U32 init_x;
    MS_U32 init_y;
    MS_U32 x;
    MS_U32 y;
} GE_ScaleInfo;

typedef struct
{
    GE_BufFmt fmt;
    MS_U8 u8BaseAlign;
    MS_U8 u8PitchAlign;
    MS_U8 u8Non1pAlign;
    MS_U8 u8HeightAlign;
    MS_U8 u8StretchAlign;
    MS_U8 u8TileBaseAlign;
    MS_U8 u8TileWidthAlign;
    MS_U8 u8TileHeightAlign;
    MS_U32 u32CapFlags;
} GE_FmtCaps;

typedef struct
{
    GE_BufFmt srcfmt;
    GE_BufFmt dstfmt;
    MS_U16 srcpit;
    MS_U16 dstpit;
    MS_PHY srcaddr;
    MS_PHY dstaddr;
    GE_TLB_Mode tlbmode;
    MS_PHY tlbsrcaddr;
    MS_PHY tlbdstaddr;
    MS_BOOL bEnflushtlbtable;
} GE_BufInfo;

typedef struct
{
    MS_U8 verctrl[32];
    MS_U16 gedump[128];
    MS_U32 semstaus;
} GE_DbgInfo;

typedef struct
{
    MS_U8 b;
    MS_U8 g;
    MS_U8 r;
    MS_U8 a;
} GE_RgbColor;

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
} GE_BlinkData;

typedef struct
{
    GE_Rect dstBlock;
    GE_BufFmt fmt;
    union
    {
        GE_RgbColor color;
        GE_BlinkData blink_data;
    };
    MS_U32 u32LineWidth;
} GE_OVAL_FILL_INFO;

typedef enum
{
    E_GE_BUF_DST = 0,
    E_GE_BUF_SRC = 1,
} GE_BufType;

typedef enum
{
    E_GE_YUV_RGB2YUV_PC = 0,
    E_GE_YUV_RGB2YUV_255 = 1,
} GE_Csc_Rgb2Yuv;

typedef enum
{
    E_GE_YUV_OUT_255 = 0,
    E_GE_YUV_OUT_PC = 1,
} GE_YUV_OutRange;

typedef enum
{
    E_GE_YUV_IN_255 = 0,
    E_GE_YUV_IN_127 = 1,
} GE_YUV_InRange;

typedef enum
{
    E_GE_YUV_YVYU = 0,
    E_GE_YUV_YUYV = 1,
    E_GE_YUV_VYUY = 2,
    E_GE_YUV_UYVY = 3,
} GE_YUV_422;

typedef struct
{
    GE_Csc_Rgb2Yuv rgb2yuv;
    GE_YUV_OutRange out_range;
    GE_YUV_InRange in_range;
    GE_YUV_422 dst_fmt;
    GE_YUV_422 src_fmt;
} GE_YUVMode;

typedef enum
{
    E_GE_WP_IN_RANGE = 0,
    E_GE_WP_OUT_RANGE = 1,
    E_GE_WP_DISABLE = 255,
} GE_WPType;

typedef struct
{
    void *pInstance;
    MS_U32 u32GE_DRV_Version;
    MS_BOOL bGEMode4MultiProcessAccess;
    MS_S32 s32CurrentProcess;
    MS_S32 s32CurrentThread;
    GE_BufInfo pBufInfo;
} GE_Context;

typedef struct
{
    MS_U32 flags;
    GE_Rect src;
    GE_DstBitBltType dst;
    GE_ScaleInfo *scaleinfo;
} PatchBitBltInfo;

typedef enum
{
    E_GE_DONOTHING = 0,
    E_GE_NEAREST = 1,
    E_GE_REPLACE_KEY_2_CUS = 2,
} GE_StretchCKType;

typedef enum
{
    E_GE_ROTATE_0 = 0,
    E_GE_ROTATE_90 = 1,
    E_GE_ROTATE_180 = 2,
    E_GE_ROTATE_270 = 3,
} GE_RotateAngle;

typedef enum
{
    E_GE_SAVE_REG_GE_EN = 4096,
    E_GE_RESTORE_REG_GE_EN = 8192,
    E_GE_DISABLE_REG_EN = 12288,
} GE_RESTORE_REG_ACTION;

GE_Result GE_Get_Resource(GE_Context *pGECtx, MS_BOOL bHWSemLock);

GE_Result GE_Free_Resource(GE_Context *pGECtx, MS_BOOL bHWSemLock);

void MDrv_GE_Exit(void *pInstance);

GE_Result MDrv_GE_SetDither(GE_Context *pGECtx, MS_BOOL enable);

GE_Result MDrv_GE_SetOnePixelMode(GE_Context *pGECtx, MS_BOOL enable);

GE_Result MDrv_GE_SetSrcColorKey(GE_Context *pGECtx, MS_BOOL enable, GE_CKOp eCKOp, MS_U32 ck_low, MS_U32 ck_high);

GE_Result MDrv_GE_SetDstColorKey(GE_Context *pGECtx, MS_BOOL enable, GE_CKOp eCKOp, MS_U32 ck_low, MS_U32 ck_high);

GE_Result MDrv_GE_SetIntensity(GE_Context *pGECtx, MS_U32 idx, MS_U32 color);

GE_Result MDrv_GE_GetIntensity(GE_Context *pGECtx, MS_U32 idx, MS_U32 *color);

GE_Result MDrv_GE_SetROP2(GE_Context *pGECtx, MS_BOOL enable, GE_Rop2 eRop2);

GE_Result MDrv_GE_SetLinePattern(GE_Context *pGECtx, MS_BOOL enable, MS_U8 pattern, GE_LinePatRep eRep);

GE_Result MDrv_GE_ResetLinePattern(GE_Context *pGECtx);

GE_Result MDrv_GE_SetAlphaBlend(GE_Context *pGECtx, MS_BOOL enable, GE_BlendOp eBlendOp);

GE_Result MDrv_GE_SetAlphaSrc(GE_Context *pGECtx, GE_AlphaSrc eAlphaSrc);

GE_Result MDrv_GE_SetAlphaCmp(GE_Context *pGECtx, MS_BOOL enable, GE_ACmpOp eACmpOp);

GE_Result MDrv_GE_SetAlphaConst(GE_Context *pGECtx, MS_U8 aconst);

GE_Result MDrv_GE_QueryDFBBldCaps(GE_Context *pGECtx, MS_U16 *pU16SupportedBldFlags);

GE_Result MDrv_GE_EnableDFBBlending(GE_Context *pGECtx, MS_BOOL enable);

GE_Result MDrv_GE_SetDFBBldFlags(GE_Context *pGECtx, MS_U16 u16DFBBldFlags);

GE_Result MDrv_GE_SetDFBBldOP(GE_Context *pGECtx, GE_DFBBldOP geSrcBldOP, GE_DFBBldOP geDstBldOP);

GE_Result MDrv_GE_SetDFBBldConstColor(GE_Context *pGECtx, GE_RgbColor geRgbColor);

GE_Result MDrv_GE_SetClipWindow(GE_Context *pGECtx, GE_Rect *rect);

GE_Result MDrv_GE_GetClipWindow(GE_Context *pGECtx, GE_Rect *rect);

GE_Result MDrv_GE_SetItalic(GE_Context *pGECtx, MS_U8 x_offset, MS_U8 y_offset, MS_U8 delta);

GE_Result MDrv_GE_SetPalette(GE_Context *pGECtx, MS_U16 start, MS_U16 num, MS_U32 *palette);

GE_Result MDrv_GE_SetYUVMode(GE_Context *pGECtx, GE_YUVMode *mode);

GE_Result MDrv_GE_SetSrcBuffer(GE_Context *pGECtx, GE_BufFmt src_fmt, MS_U16 pix_width, MS_U16 pix_height, MS_PHY addr, MS_U16 pitch, MS_U32 flags);

GE_Result MDrv_GE_SetDstBuffer(GE_Context *pGECtx, GE_BufFmt dst_fmt, MS_U16 pix_width, MS_U16 pix_height, MS_PHY addr, MS_U16 pitch, MS_U32 flags);

GE_Result MDrv_GE_DrawLine(GE_Context *pGECtx, GE_Point *v0, GE_Point *v1, MS_U32 color, MS_U32 color2, MS_U32 flags, MS_U32 width);

GE_Result MDrv_GE_FillRect(GE_Context *pGECtx, GE_Rect *rect, MS_U32 color, MS_U32 color2, MS_U32 flags);

GE_Result MDrv_GE_WaitIdle(GE_Context *pGECtx);

GE_Result MDrv_GE_GetBufferInfo(GE_Context *pGECtx, GE_BufInfo *bufinfo);

GE_Result MDrv_GE_BitBltEX(GE_Context *pGECtx, GE_Rect *src, GE_DstBitBltType *dst, MS_U32 flags, GE_ScaleInfo *scaleinfo);

GE_Result MDrv_GE_BitBltByTwoSourceBuffer(GE_Context *pGECtx, GE_BufFmt dst_fmt, GE_Rect *pSrc0Rect, GE_Rect *pSrc1Rect, GE_Rect *pDestRect, MS_PHY addr, MS_U16 pitch, MS_U32 flags, GE_ScaleInfo *scaleinfo);

GE_Result MDrv_GE_GetFmtCaps(GE_Context *pGECtx, GE_BufFmt fmt, GE_BufType type, GE_FmtCaps *caps);

GE_Result MDrv_GE_Init(void *pInstance, GE_Config *cfg, GE_Context **ppGECtx);

GE_Result MDrv_GE_GetConfig(GE_Config *cfg);

GE_Result MDrv_GE_WriteProtect(GE_Context *pGECtx, MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GE_WPType eWPType);

GE_Result MDrv_GE_SetAlpha_ARGB1555(GE_Context *pGECtx, MS_U8 coef);

GE_Result MDrv_GE_GetAlpha_ARGB1555(GE_Context *pGECtx, MS_U8 *coef);

GE_Result MDrv_GE_SetAlphaThr_ARGB1555(GE_Context *pGECtx, MS_U8 coef);

GE_Result MDrv_GE_GetAlphaThr_ARGB1555(GE_Context *pGECtx, MS_U8 *coef);

GE_Result MDrv_GE_SetTAGID(GE_Context *pGECtx, MS_U16 u16tag);

GE_Result MDrv_GE_GetTAGID(GE_Context *pGECtx, MS_U16 *u16tag);

GE_Result MDrv_GE_WaitTAGID(GE_Context *pGECtx, MS_U16 tagID);

GE_Result MDrv_GE_GetNextTAGID(GE_Context *pGECtx, MS_BOOL bStepTagBefore, MS_U16 *u16NextTagID);

GE_Result MDrv_GE_SetNextTAGID(GE_Context *pGECtx, MS_U16 *tagID);

GE_Result MDrv_GE_SetDbgLevel(GE_Context *pGECtx, MS_U32 level);

GE_Result MDrv_GE_GetInfo(GE_Context *pGECtx, GE_DbgInfo *dbg);

GE_Result MDrv_GE_EnableVCmdQueue(GE_Context *pGECtx, MS_U16 blEnable);

GE_Result MDrv_GE_SetVCmdBuffer(GE_Context *pGECtx, MS_PHY PhyAddr, GE_VcmqBufSize enBufSize);

GE_Result MDrv_GE_SetVCmd_W_Thread(GE_Context *pGECtx, MS_U8 u8W_Threshold);

GE_Result MDrv_GE_SetVCmd_R_Thread(GE_Context *pGECtx, MS_U8 u8R_Threshold);

MS_U32 GE_Divide2Fixed(MS_U16 u16x, MS_U16 u16y, MS_U8 nInteger, MS_U8 nFraction, MS_U16 mole);

GE_Result MDrv_GE_SetStrBltSckType(GE_Context *pGECtx, GE_StretchCKType TYPE, MS_U32 *CLR);

GE_Result MDrv_GE_Get_GetHK(GE_Context *pGECtx, MS_BOOL *bIsHK);

GE_Result MDrv_GE_Set_SetHK(GE_Context *pGECtx, MS_BOOL bIsHK);

GE_Result MDrv_GE_DrawOval(GE_Context *pGECtx, GE_OVAL_FILL_INFO *pOval);

MS_U8 _GFXAPI_MIU_ID(MS_PHY ge_fbaddr);

MS_PHY _GFXAPI_PHYS_ADDR_IN_MIU(MS_PHY ge_fbaddr);

GE_Result MDrv_GE_SetClock(GE_Context *pGECtx, MS_BOOL bEnable);

GE_Result MDrv_GE_Chip_Proprity_Init(GE_Context *pGECtx, GE_CHIP_PROPERTY **ppGeChipPro);

MS_BOOL _GE_TextOutPatch(GE_Context *pGECtx);

GE_Result MDrv_GE_SetPowerState(GE_Context *pGECtx, EN_POWER_MODE u16PowerState, void *pModule);

GE_Result MDrv_GE_STR_SetPowerState(EN_POWER_MODE u16PowerState, void *pModule);

GE_Result MDrv_GE_SetTLBMode(GE_Context *pGECtx, GE_TLB_Mode tlb_type);

GE_Result MDrv_GE_SetTLBSrcBaseAddr(GE_Context *pGECtx, MS_PHY phyaddr);

GE_Result MDrv_GE_SetTLBDstBaseAddr(GE_Context *pGECtx, MS_PHY phyaddr);

GE_Result MDrv_GE_TLBFlushTable(GE_Context *pGECtx, MS_BOOL bEnable);

GE_Result MDrv_GE_SetTLBTag(GE_Context *pGECtx, MS_U16 tag);

GE_Result MDrv_GE_SetBurstMiuLen(GE_Context *pGECtx, MS_BOOL bEnable, MS_U32 u32BurstLen);

GE_Result MDrv_GE_RestoreRegInfo(GE_Context *pGECtx, GE_RESTORE_REG_ACTION eRESTORE_ACTION, MS_U16 *value);

GE_Result MDrv_SetBltScaleCoeff(MS_U16 coef);

GE_Result MDrv_GetBltScaleCoeff(MS_U16 *coef);

GE_Result MDrv_GE_EnableInterrupt(GE_Context *pGECtx);

GE_Result MDrv_GE_DisableInterrupt(GE_Context *pGECtx);

GE_Result MDrv_GE_ClearInterrupt(GE_Context *pGECtx);

MS_BOOL MDrv_GE_TagFinish(GE_Context *pGECtx, MS_U16 tagId);

MS_BOOL MDrv_GE_SupportInterrupt(GE_Context *pGECtx);

void MDrv_GE_GetIsrNum(u32 *u32IsrNum);

#endif
