#ifndef __MI_RGN_DATATYPE_
#define __MI_RGN_DATATYPE_

#include "mi_sys_datatype.h"

#define MI_RGN_MAX_HANDLE 1024
#define MI_RGN_HANDLE_NULL -1
#define MI_RGN_MAX_PALETTE_TABLE_NUM 256
#define MI_RGN_OK MI_SUCCESS
#define MI_NOTICE_RGN_BUFFER_CHANGE MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_INFO, MI_SUCCESS)
#define MI_ERR_RGN_INVALID_HANDLE MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_DEVID)
#define MI_ERR_RGN_INVALID_DEVID MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_DEVID)
#define MI_ERR_RGN_INVALID_CHNID MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_CHNID)
#define MI_ERR_RGN_ILLEGAL_PARAM MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)
#define MI_ERR_RGN_EXIST MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_EXIST)
#define MI_ERR_RGN_UNEXIST MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_UNEXIST)
#define MI_ERR_RGN_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)
#define MI_ERR_RGN_NOT_CONFIG MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_CONFIG)
#define MI_ERR_RGN_NOT_SUPPORT MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_SUPPORT)
#define MI_ERR_RGN_NOT_PERM MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_PERM)
#define MI_ERR_RGN_NOMEM MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOMEM)
#define MI_ERR_RGN_NOBUF MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOBUF)
#define MI_ERR_RGN_BUF_EMPTY MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_EMPTY)
#define MI_ERR_RGN_BUF_FULL MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_FULL)
#define MI_ERR_RGN_BADADDR MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BADADDR)
#define MI_ERR_RGN_BUSY MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUSY)
#define MI_ERR_RGN_NOTREADY MI_DEF_ERR(E_MI_MODULE_ID_RGN, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_SYS_NOTREADY)

typedef enum
{
    E_MI_RGN_MODID_VPE,
    E_MI_RGN_MODID_DIVP,
    E_MI_RGN_MODID_LDC,
    E_MI_RGN_MODID_MAX,
} MI_RGN_ModId_e;

typedef enum
{
    E_MI_RGN_TYPE_OSD,
    E_MI_RGN_TYPE_COVER,
    E_MI_RGN_TYPE_MAX,
} MI_RGN_Type_e;

typedef enum
{
    E_MI_RGN_PIXEL_FORMAT_ARGB1555,
    E_MI_RGN_PIXEL_FORMAT_ARGB4444,
    E_MI_RGN_PIXEL_FORMAT_I2,
    E_MI_RGN_PIXEL_FORMAT_I4,
    E_MI_RGN_PIXEL_FORMAT_I8,
    E_MI_RGN_PIXEL_FORMAT_RGB565,
    E_MI_RGN_PIXEL_FORMAT_ARGB8888,
    E_MI_RGN_PIXEL_FORMAT_MAX,
} MI_RGN_PixelFormat_e;

typedef struct MI_RGN_ChnPort_s
{
    MI_RGN_ModId_e eModId;
    MI_S32 s32DevId;
    MI_S32 s32ChnId;
    MI_S32 s32OutputPortId;
} MI_RGN_ChnPort_t;

typedef struct MI_RGN_Size_s
{
    MI_U32 u32Width;
    MI_U32 u32Height;
} MI_RGN_Size_t;

typedef struct MI_RGN_Bitmap_s
{
    MI_RGN_PixelFormat_e ePixelFormat;
    MI_RGN_Size_t stSize;
    void *pData;
} MI_RGN_Bitmap_t;

typedef struct MI_RGN_OsdInitParam_s
{
    MI_RGN_PixelFormat_e ePixelFmt;
    MI_RGN_Size_t stSize;
} MI_RGN_OsdInitParam_t;

typedef struct MI_RGN_Point_s
{
    MI_U32 u32X;
    MI_U32 u32Y;
} MI_RGN_Point_t;

typedef enum
{
    E_MI_RGN_ABOVE_LUMA_THRESHOLD,
    E_MI_RGN_BELOW_LUMA_THRESHOLD,
    E_MI_RGN_LUMA_THRESHOLD_BUTT,
} MI_RGN_InvertColorMode_e;

typedef enum
{
    E_MI_RGN_PIXEL_ALPHA,
    E_MI_RGN_CONSTANT_ALPHA,
} MI_RGN_AlphaMode_e;

typedef struct MI_RGN_OsdInvertColorAttr_s
{
    MI_BOOL bEnableColorInv;
    MI_RGN_InvertColorMode_e eInvertColorMode;
    MI_U16 u16LumaThreshold;
    MI_U16 u16WDivNum;
    MI_U16 u16HDivNum;
} MI_RGN_OsdInvertColorAttr_t;

typedef struct MI_RGN_OsdArgb1555Alpha_s
{
    MI_U8 u8BgAlpha;
    MI_U8 u8FgAlpha;
} MI_RGN_OsdArgb1555Alpha_t;

typedef union
{
    MI_RGN_OsdArgb1555Alpha_t stArgb1555Alpha;
    MI_U8 u8ConstantAlpha;
} MI_RGN_AlphaModePara_u;

typedef struct MI_RGN_OsdAlphaAttr_s
{
    MI_RGN_AlphaMode_e eAlphaMode;
    MI_RGN_AlphaModePara_u stAlphaPara;
} MI_RGN_OsdAlphaAttr_t;

typedef struct MI_RGN_Rect_s
{
    MI_S32 s32X;
    MI_S32 s32Y;
    MI_U32 u32Width;
    MI_U32 u32Height;
} MI_RGN_Rect_t;

typedef struct MI_RGN_CoverChnPortParam_s
{
    MI_U32 u32Layer;
    MI_RGN_Size_t stSize;
    MI_U32 u32Color;
} MI_RGN_CoverChnPortParam_t;

typedef struct MI_RGN_OsdChnPortParam_s
{
    MI_U32 u32Layer;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_OsdInvertColorAttr_t stColorInvertAttr;
} MI_RGN_OsdChnPortParam_t;

typedef struct MI_RGN_Attr_s
{
    MI_RGN_Type_e eType;
    MI_RGN_OsdInitParam_t stOsdInitParam;
} MI_RGN_Attr_t;

typedef struct MI_RGN_CoverChnParam_s
{
    MI_RGN_Rect_t stRect;
    MI_U32 u32Color;
    MI_U32 u32Layer;
} MI_RGN_CoverChnParam_t;

typedef union
{
    MI_RGN_CoverChnPortParam_t stCoverChnPort;
    MI_RGN_OsdChnPortParam_t stOsdChnPort;
} MI_RGN_ChnPortParamUnion_u;

typedef struct MI_RGN_ChnPortParam_s
{
    MI_BOOL bShow;
    MI_RGN_Point_t stPoint;
    MI_RGN_ChnPortParamUnion_u unPara;
} MI_RGN_ChnPortParam_t;

typedef struct MI_RGN_CanvasInfo_s
{
    MI_PHY phyAddr;
    MI_VIRT virtAddr;
    MI_RGN_Size_t stSize;
    MI_U32 u32Stride;
    MI_RGN_PixelFormat_e ePixelFmt;
} MI_RGN_CanvasInfo_t;

typedef struct MI_RGN_PaletteElement_s
{
    MI_U8 u8Alpha;
    MI_U8 u8Red;
    MI_U8 u8Green;
    MI_U8 u8Blue;
} MI_RGN_PaletteElement_t;

typedef struct MI_RGN_PaletteTable_s
{
    MI_RGN_PaletteElement_t astElement[MI_RGN_MAX_PALETTE_TABLE_NUM];
} MI_RGN_PaletteTable_t;

typedef struct MI_RGN_InitParam_s
{
    MI_RGN_PaletteTable_t *pstPaletteTable;
} MI_RGN_InitParam_t;

#endif
