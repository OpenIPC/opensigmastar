#ifndef _MI_FB_DATATYPE_H_
#define _MI_FB_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define MI_ERR_FB_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_FB, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef enum
{
    E_MI_FB_COLOR_FMT_RGB565 = 1,
    E_MI_FB_COLOR_FMT_ARGB4444,
    E_MI_FB_COLOR_FMT_ARGB8888 = 5,
    E_MI_FB_COLOR_FMT_ARGB1555,
    E_MI_FB_COLOR_FMT_YUV422 = 9,
    E_MI_FB_COLOR_FMT_I8 = 4,
    E_MI_FB_COLOR_FMT_I4 = 13,
    E_MI_FB_COLOR_FMT_I2,
    E_MI_FB_COLOR_FMT_INVALID = 12,
} MI_FB_ColorFmt_e;

typedef struct MI_FB_GlobalAlpha_s
{
    MI_BOOL bAlphaEnable;
    MI_BOOL bAlphaChannel;
    MI_BOOL bAlphaInvert;
    MI_U8 u8Alpha0;
    MI_U8 u8Alpha1;
    MI_U8 u8GlobalAlpha;
    MI_U8 u8Reserved;
} MI_FB_GlobalAlpha_t;

typedef struct MI_FB_ColorKey_s
{
    MI_BOOL bKeyEnable;
    MI_U8 u8Red;
    MI_U8 u8Green;
    MI_U8 u8Blue;
} MI_FB_ColorKey_t;

typedef struct MI_FB_Rectangle_s
{
    MI_U16 u16Xpos;
    MI_U16 u16Ypos;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_FB_Rectangle_t;

typedef enum
{
    E_MI_FB_OUTPUT_RGB,
    E_MI_FB_OUTPUT_YUV,
} MI_FB_OutputColorSpace_e;

typedef enum
{
    E_MI_FB_DST_IP0,
    E_MI_FB_DST_IP0_SUB,
    E_MI_FB_DST_MIXER2VE,
    E_MI_FB_DST_OP0,
    E_MI_FB_DST_VOP,
    E_MI_FB_DST_IP1,
    E_MI_FB_DST_IP1_SUB,
    E_MI_FB_DST_MIXER2OP,
    E_MI_FB_DST_VOP_SUB,
    E_MI_FB_DST_FRC,
    E_MI_FB_DST_VE,
    E_MI_FB_DST_BYPASS,
    E_MI_FB_DST_OP1,
    E_MI_FB_DST_MIXER2OP1,
    E_MI_FB_DST_DIP,
    E_MI_FB_DST_GOPScaling,
    E_MI_FB_DST_OP_DUAL_RATE,
    E_MI_FB_DST_INVALID,
} MI_FB_DstDisplayplane_e;

typedef struct MI_FB_DisplayLayerAttr_s
{
    MI_U32 u32Xpos;
    MI_U32 u32YPos;
    MI_U32 u32dstWidth;
    MI_U32 u32dstHeight;
    MI_U32 u32DisplayWidth;
    MI_U32 u32DisplayHeight;
    MI_U32 u32ScreenWidth;
    MI_U32 u32ScreenHeight;
    MI_BOOL bPreMul;
    MI_FB_ColorFmt_e eFbColorFmt;
    MI_FB_OutputColorSpace_e eFbOutputColorSpace;
    MI_FB_DstDisplayplane_e eFbDestDisplayPlane;
    MI_U32 u32SetAttrMask;
} MI_FB_DisplayLayerAttr_t;

typedef struct MI_FB_CursorImage_s
{
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Pitch;
    MI_FB_ColorFmt_e eColorFmt;
    const char *data;
} MI_FB_CursorImage_t;

typedef struct MI_FB_CursorAttr_s
{
    MI_U32 u32XPos;
    MI_U32 u32YPos;
    MI_U32 u32HotSpotX;
    MI_U32 u32HotSpotY;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_FB_ColorKey_t stColorKey;
    MI_BOOL bShown;
    MI_FB_CursorImage_t stCursorImageInfo;
    MI_U16 u16CursorAttrMask;
} MI_FB_CursorAttr_t;

typedef struct
{
    MI_U32 u32Offset;
    MI_U32 u32Length;
    MI_U32 u32MsbRight;
} MI_FB_BitField_t;

typedef struct
{
    MI_U32 u32Xres;
    MI_U32 u32Yres;
    MI_U32 u32Xres_virtual;
    MI_U32 u32Yres_virtual;
    MI_U32 u32Xoffset;
    MI_U32 u32Yoffset;
    MI_U32 u32BitsPerPixel;
    MI_U32 u32Grayscale;
    MI_FB_BitField_t stBitFieldRed;
    MI_FB_BitField_t stBitFieldGreen;
    MI_FB_BitField_t stBitFieldBlue;
    MI_FB_BitField_t stBitFieldTransp;
    MI_U32 u32Nonstd;
    MI_U32 u32Rotate;
    MI_U32 u32Reserved[5];
} MI_FB_VarScreenInfo_t;

typedef struct
{
    MI_U8 u8Id[16];
    MI_PHY phySmemStart;
    MI_U32 u32SmemLen;
    MI_U32 u32Type;
    MI_U32 u32TypeAux;
    MI_U32 u32Visual;
    MI_U16 u16XpanStep;
    MI_U16 u16YpanStep;
    MI_U16 u16YwrapStep;
    MI_U32 u32LineLength;
    MI_PHY phyMmioStart;
    MI_U32 u32MmioLen;
    MI_U32 u32Accel;
    MI_U16 u16Reserved[3];
} MI_FB_FixScreenInfo_t;

typedef struct
{
    MI_U32 u32Start;
    MI_U32 u32Len;
    MI_U16 *pu16Red;
    MI_U16 *pu16Green;
    MI_U16 *pu16Blue;
    MI_U16 *pu16Transp;
} MI_FB_Cmap_t;

#endif
