#ifndef _APIGFX_V2_H_
#define _APIGFX_V2_H_

#include "mhal_common.h"
#include "MsDevice.h"
#include "apiGFX.h"

typedef enum
{
    E_GFX_GET_BUFFERINFO = 0,
    E_GFX_GET_TAGID = 1,
    E_GFX_GET_NEXTTAGID = 2,
    E_GFX_GET_CLIP = 3,
    E_GFX_GET_INTENSITY = 4,
    E_GFX_GET_DBGINFO = 5,
    E_GFX_GET_INIT = 6,
} EN_GFX_GET_CONFIG;

typedef enum
{
    E_GFX_SET_POWERON = 0,
    E_GFX_SET_FLUSHQUEUE = 1,
    E_GFX_SET_TAGID = 2,
    E_GFX_SET_NEXTTAGID = 3,
    E_GFX_SET_WAITFORTAGID = 4,
    E_GFX_SET_ONEPIXELMODE = 5,
    E_GFX_SET_DITHER = 6,
    E_GFX_SET_VQ = 7,
    E_GFX_SET_MIRROR = 8,
    E_GFX_SET_DST_MIRROR = 9,
    E_GFX_SET_ROTATE = 10,
    E_GFX_SET_ITALIC = 11,
    E_GFX_SET_NEARESTMODE = 12,
    E_GFX_SET_PALETTEOPT = 13,
    E_GFX_SET_CLIP = 14,
    E_GFX_SET_WRITEPROTECT = 15,
    E_GFX_SET_ALPHA_COMPARE = 16,
    E_GFX_SET_CSC = 17,
    E_GFX_SET_BURSTMIULEN = 18,
} EN_GFX_SET_CONFIG;

typedef enum
{
    E_GFX_SET_ABL = 0,
    E_GFX_SET_COLORKEY = 1,
    E_GFX_SET_ROP = 2,
    E_GFX_SET_DFB = 3,
    E_GFX_SET_INTENSITY = 4,
} EN_GFX_SET_ABL;

typedef enum
{
    E_LOADTEXTOUT = 1,
    E_CHARACTEROUT = 2,
} GFX_TEXTTYPE;

typedef enum
{
    E_CB_GETFONT = 1,
    E_CB_GETBMP = 2,
} EN_GFX_CB_MODE;

typedef enum
{
    E_MISC_EXIT = 1,
    E_MISC_CLEAR_FRAME_BY_WORLD = 2,
    E_MISC_CLEAR_FRAME = 3,
    E_MISC_LINE_PATTERN_RESET = 4,
    E_MISC_LINE_PATTERN = 5,
    E_MISC_BEGINE_DRAW = 6,
    E_MISC_END_DRAW = 7,
    E_MISC_DEBUG_LEVEL = 8,
    E_MISC_SET_HK = 9,
    E_MISC_GET_HK = 10,
    E_MISC_PATCH_MODE = 11,
    E_MISC_STR_BLT_SCK_TYPE = 12,
    E_MISC_SET_ALB_1555 = 13,
    E_MISC_GET_ALB_1555 = 14,
    E_MISC_SET_ALBThr_1555 = 15,
    E_MISC_GET_ALBThr_1555 = 16,
    E_MISC_SET_SCALLCOEFF = 17,
    E_MISC_GET_SCALLCOEFF = 18,
} EN_GFX_MISC_MODE;

typedef enum
{
    GFX_SRC_INFO = 1,
    GFX_DST_INFO = 2,
    GFX_DFB_INFO = 4,
    GFX_ABL_INFO = 8,
    GFX_SRC_CLRKEY_INFO = 16,
    GFX_DST_CLRKEY_INFO = 32,
    GFX_ALPHA_CMP_INFO = 64,
    GFX_CLIP_INFO = 128,
    GFX_SRC_MIRROR_INFO = 256,
    GFX_DST_MIRROR_INFO = 512,
    GFX_ROTATE_INFO = 1024,
    GFX_CSC_INFO = 2048,
    GFX_STR_BLT_SCK_INFO = 4096,
    GFX_NEAREST_INFO = 8192,
    GFX_DITHER_INFO = 16384,
} GFX_FireInfo_Enum;

typedef struct
{
    GFX_BufferInfo *pBufInfo;
    MS_U32 u32OffsetByte;
} GFX_Src_BufferInfo;

typedef struct
{
    GFX_BufferInfo *pBufInfo;
    MS_U32 u32OffsetByte;
} GFX_Dst_BufferInfo;

struct _GFX_GET_BUFFERINFO
{
    GFX_Src_BufferInfo *pSrcbufInfo;
    GFX_Dst_BufferInfo *pDstbufInfo;
} __attribute__((packed));

typedef struct _GFX_GET_BUFFERINFO GFX_Get_BufferInfo;

typedef struct
{
    MS_BOOL bEnable;
    GFX_ColorKeyMode eOpMode;
    GFX_Buffer_Format eFmt;
    void *pS_color;
    void *pE_color;
} __attribute__((packed)) GFX_Set_Src_ColorKey;

typedef struct
{
    MS_BOOL bEnable;
    GFX_ColorKeyMode eOpMode;
    GFX_Buffer_Format eFmt;
    void *pS_color;
    void *pE_color;
} __attribute__((packed)) GFX_Set_Dst_ColorKey;

typedef struct
{
    MS_BOOL bEnable;
    GFX_ColorKeyMode eOpMode;
    GFX_Buffer_Format eFmt;
    MS_U32 S_color;
    MS_U32 E_color;
} __attribute__((packed)) GFX_Set_Src_ColorKey_Ex;

typedef struct
{
    MS_BOOL bEnable;
    GFX_ColorKeyMode eOpMode;
    GFX_Buffer_Format eFmt;
    MS_U32 S_color;
    MS_U32 E_color;
} __attribute__((packed)) GFX_Set_Dst_ColorKey_Ex;

typedef struct
{
    GFX_StretchCKType type;
    GFX_RgbColor color;
} __attribute__((packed)) GFX_SetStrBltSckType;

typedef struct
{
    MS_U32 u32VCmdQSize;
    MS_PHY u32VCmdQAddr;
    MS_BOOL bIsHK;
    MS_BOOL bIsCompt;
} __attribute__((packed, aligned(2))) GFX_Init_Config;

typedef struct
{
    MS_U32 u32Id;
    MS_U32 *pColor;
} __attribute__((packed)) GFX_Get_Intensity;

typedef struct
{
    EN_GFX_CAPS eCapType;
    MS_U32 *pRet;
    MS_U32 Ret_Size;
} __attribute__((packed)) GFX_Get_CAPS;

typedef struct
{
    MS_BOOL bStepTagBefore;
    MS_U16 *pTagID;
} __attribute__((packed)) GFX_Get_NextTagID;

typedef struct
{
    MS_BOOL bEnable;
    GFX_BlendCoef eABLCoef;
    GFX_AlphaSrcFrom eDb_abl;
    MS_U8 u8Alpha_Const;
} __attribute__((packed)) GFX_Set_ABL;

struct _GFX_SET_COLORKEY
{
    MS_U32 ColorKey_Type;
    GFX_Set_Src_ColorKey *pSrcbufInfo;
    GFX_Set_Dst_ColorKey *pDstbufInfo;
} __attribute__((packed));

typedef struct _GFX_SET_COLORKEY GFX_Set_Colorkey;

typedef struct
{
    MS_BOOL bEnable;
    GFX_ROP2_Op eRopMode;
} __attribute__((packed)) GFX_Set_ROP;

typedef struct
{
    MS_BOOL bEnable;
    GFX_DFBBldOP eSrcBldOP;
    GFX_DFBBldOP eDstBldOP;
    GFX_RgbColor sRGBColor;
    MS_U16 u16DFBBldFlags;
} __attribute__((packed)) GFX_Set_DFB;

typedef struct
{
    MS_U32 u32Id;
    GFX_Buffer_Format eFmt;
    MS_U32 *pColor;
} __attribute__((packed)) GFX_Set_Intensity;

typedef struct
{
    MS_BOOL bEnable;
    MS_PHY u32Addr;
    GFX_VcmqBufSize enBufSize;
    MS_U8 u8R_Threshold;
    MS_U8 u8W_Threshold;
} __attribute__((packed)) GFX_Set_VQ;

typedef struct
{
    MS_BOOL bMirrorX;
    MS_BOOL bMirrorY;
} GFX_Set_Mirror;

typedef struct
{
    MS_BOOL bEnable;
    MS_U8 u8Ini_line;
    MS_U8 u8Ini_dis;
    MS_U8 u8Delta;
} GFX_Set_Italic;

typedef struct
{
    MS_U8 u8Miu;
    MS_PHY u32Addr_Low;
    MS_PHY u32Addr_High;
    GFX_WPType eWPType;
} __attribute__((packed)) GFX_Set_WriteProtect;

typedef struct
{
    MS_BOOL enable;
    GFX_ACmpOp eMode;
} __attribute__((packed)) GFX_Set_AlphaCompare;

typedef struct
{
    GFX_PaletteEntry *pPalArray;
    MS_U16 u32PalStart;
    MS_U16 u32PalEnd;
} GFX_Set_PaletteOpt;

typedef struct
{
    GFX_YUV_Rgb2Yuv mode;
    GFX_YUV_OutRange yuv_out_range;
    GFX_YUV_InRange uv_in_range;
    GFX_YUV_422 srcfmt;
    GFX_YUV_422 dstfmt;
} __attribute__((packed)) GFX_Set_CSC;

typedef struct
{
    GFX_Point *pV0;
    GFX_Point *pV1;
} __attribute__((packed)) GFX_Set_Clip_Property;

typedef struct
{
    GFX_Point *pV0;
    GFX_Point *pV1;
} __attribute__((packed)) GFX_Get_Clip_Property;

typedef struct
{
    GFX_Point V0;
    GFX_Point V1;
} GFX_Set_Clip_Property_Ex;

typedef struct
{
    GFX_FireInfo_Enum eFireInfo;
    GFX_BufferInfo SrcbufInfo;
    MS_U32 u32SrcOffsetofByte;
    GFX_BufferInfo DstbufInfo;
    MS_U32 u32DstOffsetofByte;
    GFX_Set_DFB GFXSetDFB;
    GFX_Set_ABL GFXSetABL;
    GFX_Set_Src_ColorKey_Ex GFXSetSrcColorKey;
    GFX_Set_Dst_ColorKey_Ex GFXSetDstColorKey;
    GFX_Set_AlphaCompare GFXSetAlphaCmp;
    GFX_Set_Clip_Property_Ex GFXSetClip;
    GFX_Set_Mirror GFXSetMirror;
    GFX_Set_Mirror GFXSetDstMirror;
    GFX_RotateAngle GFXSetAngle;
    GFX_Set_CSC GFXSetCSC;
    GFX_SetStrBltSckType sttype;
    MS_BOOL bNearest;
    MS_BOOL bDither;
} __attribute__((packed)) GFX_FireInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_RectFillInfo *pRectFillInfo;
} GFX_Set_RectFillInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_TriFillInfo *pTriFillInfo;
} GFX_Set_TriFillInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_SpanFillInfo *pSpanFillInfo;
} GFX_Set_SpanFillInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_DrawRect *pDrawRect;
    GFX_ScaleInfo *pScaleInfo;
    MS_U32 u32DrawFlag;
    void *pIntensity;
} __attribute__((packed)) GFX_BitBltInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_Dst_BufferInfo *pDstbufInfo;
    GFX_DrawTwoSourceRect *pDrawTwoSrcRect;
    MS_U32 u32DrawFlag;
} __attribute__((packed)) GFX_TwoSrc_BitBltInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    MS_S32 handle;
    GFX_DrawBmpInfo *pBmpInfo;
} GFX_Bitmap;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_CharInfo *pChar;
    GFX_TextOutInfo *pTextInfo;
} GFX_CharacterOut;

typedef struct
{
    MS_PHY StrAddr;
    MS_U32 length;
    MS_U32 ClearValue;
} __attribute__((packed)) GFX_ClearFrameBuffer;

typedef struct
{
    MS_BOOL enable;
    MS_U8 linePattern;
    MS_U8 repeatFactor;
} GFX_SetLinePattern;

typedef struct
{
    MS_PHY tlb_src_addr;
    MS_PHY tlb_dst_addr;
} GFX_SetTLB_Addr;

typedef enum
{
    E_GFX_INIT_VER0 = 0,
} EN_GFX_INIT_VER;

typedef enum
{
    E_GFX_GET_INFO_VER0 = 0,
} EN_GFX_GET_INFO_VER;

typedef enum
{
    E_GFX_GET_CAPS_VER0 = 0,
} EN_GFX_GET_CAPS_VER;

typedef enum
{
    E_GFX_LINEDRAW_VER0 = 0,
} EN_GFX_LINEDRAW_VER;

typedef enum
{
    E_GFX_RECTFILL_VER0 = 0,
} EN_GFX_RECTFILL_VER;

typedef enum
{
    E_GFX_TRIFILL_VER0 = 0,
} EN_GFX_TRIFILL_VER;

typedef enum
{
    E_GFX_SPANFILL_VER0 = 0,
} EN_GFX_SPANFILL_VER;

typedef enum
{
    E_GFX_BITBLT_VER0 = 0,
} EN_GFX_BITBLT_VER;

typedef enum
{
    E_GFX_ABL_VER0 = 0,
} EN_GFX_ABL_VER;

typedef enum
{
    E_GFX_SET_CONFIG_VER0 = 0,
} EN_GFX_SET_CONFIG_VER;

typedef enum
{
    E_GFX_GET_CONFIG_VER0 = 0,
} EN_GFX_GET_CONFIG_VER;

typedef enum
{
    E_GFX_BITMAP_VER0 = 0,
} EN_GFX_BITMAP_VER;

typedef enum
{
    E_GFX_TEXT_VER0 = 0,
} EN_GFX_TEXTOUT_VER;

typedef enum
{
    E_GFX_POWERSTATE_VER0 = 0,
} EN_GFX_POWERSTATE_VER;

typedef enum
{
    E_GFX_CB_VER0 = 0,
} EN_GFX_CB_VER;

typedef enum
{
    E_GFX_MISC_VER0 = 0,
} EN_GFX_MISC_VER;

typedef enum
{
    E_GFX_TLB_VER0 = 0,
} EN_GFX_TLB_VER;

typedef enum
{
    E_GFX_DRAW_OVAL_VER0 = 0,
} EN_GFX_DRAW_OVAL_VER;

typedef struct
{
    EN_GFX_INIT_VER eVerType;
    GFX_Init_Config *pGFX_Init;
    MS_U32 u32Size;
} __attribute__((packed, aligned(2))) GFX_INIT_ARGS;

typedef struct
{
    EN_GFX_GET_INFO_VER eVerType;
    EN_GFX_GET_CONFIG eGFX_GetConfig;
    void *pGFX_GetInfo;
    MS_U32 u32Size;
} GFX_GETINFO_ARGS;

typedef struct
{
    EN_GFX_GET_CAPS_VER eVerType;
    EN_GFX_CAPS eCaps;
    void *pGFX_GetCaps;
    MS_U32 u32Size;
} GFX_GETCAPS_ARGS;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_DrawLineInfo *pDrawLineInfo;
} GFX_Set_DrawLineInfo;

typedef struct
{
    EN_GFX_LINEDRAW_VER eVerType;
    GFX_Set_DrawLineInfo *pLineInfo;
    MS_U32 u32Size;
} GFX_LINEDRAW_ARGS;

typedef struct
{
    EN_GFX_RECTFILL_VER eVerType;
    GFX_Set_RectFillInfo *pFillBlock;
    MS_U32 u32Size;
} GFX_RECTFILL_ARGS;

typedef struct
{
    EN_GFX_TRIFILL_VER eVerType;
    GFX_Set_TriFillInfo *pFillBlock;
    MS_U32 u32Size;
} GFX_TRIFILL_ARGS;

typedef struct
{
    EN_GFX_SPANFILL_VER eVerType;
    GFX_Set_SpanFillInfo *pFillBlock;
    MS_U32 u32Size;
} GFX_SPANFILL_ARGS;

typedef struct
{
    EN_GFX_BITBLT_VER eVerType;
    GFX_BitBltInfo *pGFX_BitBlt;
    MS_U32 u32Size;
} GFX_BITBLT_ARGS;

typedef struct
{
    EN_GFX_BITBLT_VER eVerType;
    GFX_TwoSrc_BitBltInfo *pGFX_TwoSrc_BitBlt;
    MS_U32 u32Size;
} GFX_TWOSRC_BITBLT_ARGS;

typedef struct
{
    EN_GFX_ABL_VER eVerType;
    EN_GFX_SET_ABL eGFX_SetABL;
    void *pGFX_ABL;
    MS_U32 u32Size;
} GFX_ABL_ARGS;

typedef struct
{
    EN_GFX_SET_CONFIG_VER eVerType;
    EN_GFX_SET_CONFIG eGFX_SetConfig;
    void *pGFX_ConfigInfo;
    MS_U32 u32Size;
} __attribute__((packed)) GFX_SETCONFIG_ARGS;

typedef struct
{
    EN_GFX_GET_CONFIG_VER eVerType;
    EN_GFX_GET_CONFIG eGFX_GetConfig;
    void *pGFX_ConfigInfo;
    MS_U32 u32Size;
} GFX_GETCONFIG_ARGS;

typedef struct
{
    EN_GFX_BITMAP_VER eVerType;
    GFX_Bitmap *pGFX_Bitmap;
    MS_U32 u32Size;
} GFX_BITMAP_ARGS;

typedef struct
{
    EN_GFX_TEXTOUT_VER eVerType;
    GFX_TEXTTYPE eGFX_TextType;
    void *pGFX_TextOut;
    MS_U32 u32Size;
} GFX_TEXTOUT_ARGS;

typedef struct
{
    EN_GFX_POWERSTATE_VER eVerType;
    EN_POWER_MODE eGFX_PowerStateType;
    void *pGFX_PowerState;
    MS_U32 u32Size;
} GFX_POWERSTATE_ARGS;

typedef struct
{
    EN_GFX_CB_VER eVerType;
    EN_GFX_CB_MODE eGFX_CBType;
    void *pGFX_CBInfo;
    MS_U32 u32Size;
} GFX_CB_ARGS;

typedef struct
{
    EN_GFX_MISC_VER eVerType;
    EN_GFX_MISC_MODE eGFX_MISCType;
    void *pGFX_Info;
    MS_U32 u32Size;
} GFX_MISC_ARGS;

typedef enum
{
    E_GFX_TLB_SET_MODE = 0,
    E_GFX_TLB_SET_ADDR = 1,
    E_GFX_TLB_FLUSH_TABLE = 2,
    E_GFX_TLB_TAG = 3,
} EN_GFX_TLB_CMD;

struct _GFX_TLB_ARGS
{
    EN_GFX_TLB_CMD en_cmd;
    EN_GFX_TLB_VER eVerType;
    EN_GFX_TLB_Mode TLB_mode;
    void *psetting;
    MS_U32 u32Size;
} __attribute__((packed));

typedef struct _GFX_TLB_ARGS GFX_TLB_ARGS;

typedef struct
{
    EN_GFX_DRAW_OVAL_VER eVerType;
    void *psetting;
    MS_U32 u32Size;
} GFX_DRAW_OVAL_ARGS;

typedef struct
{
    MS_BOOL *pbFinished;
    MS_U16 tagId;
} __attribute__((packed)) GFX_Get_TagId_Status;

typedef struct
{
    MS_BOOL *pbSupport;
} GFX_Get_Support_INT;

#endif
