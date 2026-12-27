#ifndef _MHAL_RGN_DATATYPE_H_
#define _MHAL_RGN_DATATYPE_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MHAL_RGN_ChipCapOps_s MHAL_RGN_ChipCapOps_t;
typedef struct MHAL_RGN_CmdBuf_s MHAL_RGN_CmdBuf_t;
typedef struct MHAL_RGN_InternalApis_s MHAL_RGN_InternalApis_t;
typedef struct MHAL_RGN_OutCoordInfo_s MHAL_RGN_OutCoordInfo_t;
typedef struct MHAL_RGN_PointS16_s MHAL_RGN_PointS16_t;
typedef struct MHAL_RGN_ResolutionConfig_s MHAL_RGN_ResolutionConfig_t;
typedef struct MHAL_RGN_WindowConfig_s MHAL_RGN_WindowConfig_t;
typedef struct MHAL_RGN_WindowLineConfig_s MHAL_RGN_WindowLineConfig_t;

#include "mhal_common.h"
#include "mi_common_datatype.h"

typedef enum
{
    E_MHAL_RGN_DEV_TYPE_GOP = 0,
    E_MHAL_RGN_DEV_TYPE_MFF = 1,
    E_MHAL_RGN_DEV_TYPE_CI = 2,
    E_MHAL_RGN_DEV_TYPE_IFCD = 3,
    E_MHAL_RGN_DEV_TYPE_MAX = 4,
} MHAL_RGN_DevType_e;

typedef enum
{
    E_MHAL_RGN_MFF_TYPE_COVER = 0,
    E_MHAL_RGN_MFF_TYPE_MOSAIC = 1,
    E_MHAL_RGN_MFF_TYPE_FRAME = 2,
    E_MHAL_RGN_MFF_TYPE_MAX = 3,
} MHAL_RGN_MffType_e;

typedef enum
{
    E_MHAL_RGN_TARGET_TYPE_SCL = 0,
    E_MHAL_RGN_TARGET_TYPE_SCL_RDMA = 1,
    E_MHAL_RGN_TARGET_TYPE_SCL_ISP = 2,
    E_MHAL_RGN_TARGET_TYPE_DISP_UI = 3,
    E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 = 4,
    E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1 = 5,
    E_MHAL_RGN_TARGET_TYPE_LDC = 6,
    E_MHAL_RGN_TARGET_TYPE_VENC = 7,
    E_MHAL_RGN_TARGET_TYPE_JPE = 8,
    E_MHAL_RGN_TARGET_TYPE_SCL_VEDC = 9,
    E_MHAL_RGN_TARGET_TYPE_SCL_DISP = 10,
    E_MHAL_RGN_TARGET_TYPE_MAX = 11,
} MHAL_RGN_TargetType_e;

typedef enum
{
    E_MHAL_RGN_GOP_IRQ_TYPE_VSYNC = 0,
    E_MHAL_RGN_GOP_IRQ_TYPE_TIMEOUT = 1,
    E_MHAL_RGN_GOP_IRQ_TYPE_ERROR = 2,
    E_MHAL_RGN_GOP_IRQ_TYPE_MAX = 3,
} MHAL_RGN_GopIrqType_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ALPHA_CONSTANT = 0,
    E_MHAL_GOP_GWIN_ALPHA_PIXEL = 1,
    E_MHAL_GOP_GWIN_ALPHA_NUM = 2,
} MHAL_RGN_GopGwinAlphaType_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ARGB1555_ALPHA0 = 0,
    E_MHAL_GOP_GWIN_ARGB1555_ALPHA1 = 1,
    E_MHAL_GOP_GWIN_ARGB1555_ALPHA_MAX = 2,
} MHAL_RGN_GopGwinArgb1555AlpahType_e;

typedef enum
{
    E_MHAL_GOP_BLEND_SRC_ALPHA_DEST_ALPHA = 0,
    E_MHAL_GOP_BLEND_SRC_ALPHA_PALNE_DEST_PLANE = 1,
    E_MHAL_GOP_BLEND_SRC_DEST_ALPHA = 2,
    E_MHAL_GOP_BLEND_SRC_PLANE_DEST_ALPHA_PLANE = 3,
    E_MHAL_GOP_BLEND_NUM = 4,
} MHAL_RGN_GopBlendType_e;

typedef enum
{
    E_MHAL_GOP_OUT_FMT_RGB = 0,
    E_MHAL_GOP_OUT_FMT_YUV = 1,
    E_MHAL_GOP_OUT_FMT_NUM = 2,
} MHAL_RGN_GopOutFmtType_e;

typedef enum
{
    E_MHAL_GOP_PIXEL_FORMAT_ARGB1555 = 0,
    E_MHAL_GOP_PIXEL_FORMAT_ARGB4444 = 1,
    E_MHAL_GOP_PIXEL_FORMAT_I2 = 2,
    E_MHAL_GOP_PIXEL_FORMAT_I4 = 3,
    E_MHAL_GOP_PIXEL_FORMAT_I8 = 4,
    E_MHAL_GOP_PIXEL_FORMAT_RGB565 = 5,
    E_MHAL_GOP_PIXEL_FORMAT_ARGB8888 = 6,
    E_MHAL_GOP_PIXEL_FORMAT_UV8Y8 = 7,
    E_MHAL_GOP_PIXEL_FORMAT_ABGR8888 = 8,
    E_MHAL_GOP_PIXEL_FORMAT_ABGR1555 = 9,
    E_MHAL_GOP_PIXEL_FORMAT_ABGR4444 = 10,
    E_MHAL_GOP_PIXEL_FORMAT_BGR565 = 11,
    E_MHAL_GOP_PIXEL_FORMAT_MAX = 12,
} MHAL_RGN_GopPixelFormat_e;

typedef enum
{
    E_MHAL_GOP_ENC_MD_VENC_H264 = 0,
    E_MHAL_GOP_ENC_MD_VENC_H265 = 1,
    E_MHAL_GOP_ENC_MD_VENC_AV1 = 2,
    E_MHAL_GOP_ENC_MD_JPE_420 = 3,
    E_MHAL_GOP_ENC_MD_JPE_422 = 4,
    E_MHAL_GOP_ENC_MD_MAX = 5,
} MHAL_RGN_GopEncMode_e;

typedef enum
{
    E_MHAL_GOP_DST_FRONT = 0,
    E_MHAL_GOP_DST_BACK = 1,
    E_MHAL_GOP_DST_MAX = 2,
} MHAL_RGN_GopDestType_e;

typedef enum
{
    E_MHAL_RGN_MFF_BLOCK_SIZE_4 = 0,
    E_MHAL_RGN_MFF_BLOCK_SIZE_8 = 1,
    E_MHAL_RGN_MFF_BLOCK_SIZE_16 = 2,
    E_MHAL_RGN_MFF_BLOCK_SIZE_32 = 3,
    E_MHAL_RGN_MFF_BLOCK_SIZE_64 = 4,
    E_MHAL_RGN_MFF_BLOCK_SIZE_128 = 5,
    E_MHAL_RGN_MFF_BLOCK_SIZE_256 = 6,
    E_MHAL_RGN_MFF_BLOCK_SIZE_MAX = 7,
} MHAL_RGN_MffBlockSize_e;

typedef enum
{
    E_MHAL_RGN_MFF_COLOR_MODE_PALETTE = 0,
    E_MHAL_RGN_MFF_COLOR_MODE_YUV = 1,
    E_MHAL_RGN_MFF_COLOR_MODE_MAX = 2,
} MHAL_RGN_MffColorMode_e;

typedef enum
{
    E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_1 = 0,
    E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_2 = 1,
    E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_4 = 2,
    E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_8 = 3,
    E_MHAL_RGN_MFF_MAP_BLOCK_SIZE_MAX = 4,
} MHAL_RGN_MffMapBlockSize_e;

typedef enum
{
    E_MHAL_RGN_COLOR_INVERT_CAL_MODE_Y_ONLY = 0,
    E_MHAL_RGN_COLOR_INVERT_CAL_MODE_YUYV = 1,
    E_MHAL_RGN_COLOR_INVERT_CAL_MODE_MAX = 2,
} MHAL_RGN_ColorInvertCalMode_e;

typedef enum
{
    E_MHAL_RGN_COLOR_INVERT_STORAGE_MODE_CURR_ONLY = 0,
    E_MHAL_RGN_COLOR_INVERT_STORAGE_MODE_CURR_1_PRE_1 = 1,
    E_MHAL_RGN_COLOR_INVERT_STORAGE_MODE_CURR_1_PRE_3 = 2,
    E_MHAL_RGN_COLOR_INVERT_STORAGE_MODE_CURR_1_PRE_7 = 3,
    E_MHAL_RGN_COLOR_INVERT_STORAGE_MODE_MAX = 4,
} MHAL_RGN_ColorInvertStorageMode_e;

typedef enum
{
    E_MHAL_RGN_COLOR_INVERT_BLOCK_SIZE_32 = 0,
    E_MHAL_RGN_COLOR_INVERT_BLOCK_SIZE_64 = 1,
    E_MHAL_RGN_COLOR_INVERT_BLOCK_SIZE_128 = 2,
    E_MHAL_RGN_COLOR_INVERT_BLOCK_SIZE_256 = 3,
    E_MHAL_RGN_COLOR_INVERT_BLOCK_SIZE_MAX = 4,
} MHAL_RGN_ColorInvertBlockSize_e;

typedef enum
{
    E_MHAL_RGN_AREA_TYPE_RECT = 0,
    E_MHAL_RGN_AREA_TYPE_LINE = 1,
    E_MHAL_RGN_AREA_TYPE_MAX = 2,
} MHAL_RGN_AreaType_e;

typedef enum
{
    E_MHAL_RGN_SCALEUP_TYPE_BASE = 0,
    E_MHAL_RGN_SCALEUP_TYPE_GWIN = 1,
    E_MHAL_RGN_SCALEUP_TYPE_MAX = 2,
} MHAL_RGN_ScaleUpType_e;

typedef struct
{
    MHAL_RGN_GopIrqType_e eType;
    MS_U16 u16TimeoutCnt;
    MS_BOOL bEn;
} MHAL_RGN_GopIrqConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MI_U16 u16Mode;
    MI_U16 u16Select;
    MI_U16 u16ConstAlphaValue;
} MHAL_RGN_PatternGenConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MS_BOOL bUrgent;
    MS_U32 u32DmaThrd;
} MHAL_RGN_GopDmaThresholdConfig_t;

struct MHAL_RGN_ChipCapOps_s
{
    MS_U32 (*fpGetGopGwinCnt)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetGopHAlign)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetGopVAlign)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetGopPitchAlign)(void);
    MS_U32 (*fpGetGopXPosAlign)(void);
    MS_U32 (*fpGetGopYPosAlign)(void);
    MS_U32 (*fpGetGopNumByType)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetGopScaleUpType)(MHAL_RGN_TargetType_e);
    MS_S32 (*fpGetGopGroupNum)(MHAL_RGN_TargetType_e);
    MS_S32 (*fpSetGopIrqNum)(MHAL_RGN_TargetType_e, MS_U32, MI_U32);
    MS_U32 (*fpGetGopIrqNum)(MHAL_RGN_TargetType_e, MS_U32);
    MS_S32 (*fpSetGopIrq)(MHAL_RGN_TargetType_e, MS_U32, MHAL_RGN_GopIrqConfig_t *);
    MS_S32 (*fpClearGopIrq)(MHAL_RGN_TargetType_e, MS_U32, MHAL_RGN_GopIrqType_e);
    MS_BOOL (*fpIsSupportGopIrq)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetGopWinBufferSize)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportGopPatgen)(MHAL_RGN_TargetType_e);
    MS_S32 (*fpSetGopPatgen)(MHAL_RGN_TargetType_e, MI_U8, MHAL_RGN_PatternGenConfig_t *);
    MS_S32 (*fpSetGopDmaThrd)(MHAL_RGN_TargetType_e, MI_U8, MHAL_RGN_GopDmaThresholdConfig_t *);
    MS_U32 (*fpGetGopPaletteNum)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportGopFmt)(MHAL_RGN_TargetType_e, MHAL_RGN_GopPixelFormat_e);
    MS_BOOL (*fpIsSupportGopDiffFmt)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportGopColorkey)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportGopOverlap)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportGopXOverlap)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportColorInvert)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportColorInvertBlockSize)(MHAL_RGN_TargetType_e, MHAL_RGN_ColorInvertBlockSize_e);
    MS_U32 (*fpGetColorInvertPitchAlign)(void);
    MS_U32 (*fpGetMffWinCnt)(MHAL_RGN_TargetType_e, MS_U32);
    MS_U32 (*fpGetMffWinBufferSize)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetMffGroupNum)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetMffGroupId)(MHAL_RGN_TargetType_e, MHAL_RGN_MffType_e);
    MS_U32 (*fpGetMffPaletteNum)(MHAL_RGN_TargetType_e, MS_U32);
    MS_U32 (*fpGetMffHAlign)(MHAL_RGN_TargetType_e, MHAL_RGN_MffType_e, MHAL_RGN_MffBlockSize_e);
    MS_U32 (*fpGetMffVAlign)(MHAL_RGN_TargetType_e, MHAL_RGN_MffType_e, MHAL_RGN_MffBlockSize_e);
    MS_U32 (*fpGetMffFrameMaxBorderSize)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetMffMapPitchAlign)(void);
    MS_BOOL (*fpIsSupportMffMosaicBlockSize)(MHAL_RGN_TargetType_e, MHAL_RGN_MffBlockSize_e);
    MS_BOOL (*fpIsSupportMffMosaicDiffBlock)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportMffMap)(MHAL_RGN_TargetType_e, MI_U32);
    MS_BOOL (*fpIsSupportMffRotate)(MHAL_RGN_TargetType_e, MI_U32);
    MS_BOOL (*fpIsSupportIfcd)(MHAL_RGN_TargetType_e);
    MS_U32 (*fpGetMaxCmdqSize)(MHAL_RGN_TargetType_e);
    MS_BOOL (*fpIsSupportAlpha01)(MHAL_RGN_TargetType_e);
};

typedef struct MHAL_RGN_ChipCapOps_s MHAL_RGN_ChipCapOps_t;

typedef struct
{
    MHAL_RGN_DevType_e eDevType;
    MHAL_RGN_TargetType_e eTargetType;
    MS_U32 u32Id;
} MHAL_RGN_DevAttr_t;

struct MHAL_RGN_CmdBuf_s
{
    MS_PHY phyCmdBuf;
    MS_VIRT virtCmdBuf;
    MS_U32 u32TotalSize;
    MS_U32 u32UsedSize;
};

typedef struct MHAL_RGN_CmdBuf_s MHAL_RGN_CmdBuf_t;

typedef struct
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MHAL_RGN_CmdBuf_t *pstCmdBuf;
} MHAL_RGN_CmdqConfig_t;

typedef struct
{
    MS_PHY phyAddr;
    void *pAddr;
} MHAL_RGN_BufferConfig_t;

struct MHAL_RGN_ResolutionConfig_s
{
    MS_U32 u32Width;
    MS_U32 u32Height;
};

typedef struct MHAL_RGN_ResolutionConfig_s MHAL_RGN_ResolutionConfig_t;

struct MHAL_RGN_WindowConfig_s
{
    MS_U32 u32X;
    MS_U32 u32Y;
    MS_U32 u32Width;
    MS_U32 u32Height;
};

typedef struct MHAL_RGN_WindowConfig_s MHAL_RGN_WindowConfig_t;

struct MHAL_RGN_PointS16_s
{
    MS_S16 s16X;
    MS_S16 s16Y;
};

typedef struct MHAL_RGN_PointS16_s MHAL_RGN_PointS16_t;

struct MHAL_RGN_WindowLineConfig_s
{
    MS_U32 u32Width;
    MHAL_RGN_PointS16_t stPointFrom;
    MHAL_RGN_PointS16_t stPointTo;
};

typedef struct MHAL_RGN_WindowLineConfig_s MHAL_RGN_WindowLineConfig_t;

struct MHAL_RGN_OutCoordInfo_s
{
    MS_BOOL bRotate;
    MS_S32 s32SinVal;
    MS_S32 s32CosVal;
    MHAL_RGN_PointS16_t stStart;
    MHAL_RGN_PointS16_t stEnd;
};

typedef struct MHAL_RGN_OutCoordInfo_s MHAL_RGN_OutCoordInfo_t;

typedef struct
{
    MS_U8 u8A;
    MS_U8 u8R;
    MS_U8 u8G;
    MS_U8 u8B;
} MHAL_RGN_GopPaletteEntry_t;

typedef struct
{
    MS_U8 u8Y;
    MS_U8 u8U;
    MS_U8 u8V;
} MHAL_RGN_YUVPaletteEntry_t;

typedef struct
{
    MS_U8 u8Idx;
    MHAL_RGN_GopPaletteEntry_t stEntry;
} MHAL_RGN_GopPaletteConfig_t;

typedef struct
{
    MS_U32 u32EntryNum;
    MHAL_RGN_GopPaletteEntry_t *pstEntry;
} MHAL_RGN_GopPaletteTblConfig_t;

typedef struct
{
    MHAL_RGN_WindowConfig_t stSrcWinCfg;
    MHAL_RGN_WindowConfig_t stDestWinCfg;
} MHAL_RGN_GopStretchWinConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U8 u8R;
    MS_U8 u8G;
    MS_U8 u8B;
} MHAL_RGN_GopColorKeyConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MS_BOOL bConstAlpha;
    MHAL_RGN_GopPixelFormat_e ePixelFormat;
} MHAL_RGN_GopAlphaZeroOpaqueConfig_t;

typedef struct
{
    MHAL_RGN_GopOutFmtType_e eFmt;
} MHAL_RGN_GopOutputFmtConfig_t;

typedef struct
{
    MHAL_RGN_GopEncMode_e eEncMode;
} MHAL_RGN_GopEncFormatConfig_t;

typedef struct
{
    MHAL_RGN_GopDestType_e eDestType;
} MHAL_RGN_GopDestConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MHAL_RGN_GopPixelFormat_e ePixelFormat;
} MHAL_RGN_GopGwinPixelFmtConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MS_U8 u8PaletteIdx;
} MHAL_RGN_GopGwinPaletteIdxConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MS_U32 u32Stride;
    MHAL_RGN_WindowConfig_t stWinCfg;
    MHAL_RGN_WindowConfig_t stDestWinCfg;
} MHAL_RGN_GopGwinWinConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MS_U16 u16Xoffset;
    MS_PHY phyAddr;
} MHAL_RGN_GopGwinBufferConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MS_BOOL bEn;
} MHAL_RGN_GopGwinOnOffConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MHAL_RGN_GopGwinAlphaType_e eAlphaType;
    MS_U8 u8ConstAlphaVal;
} MHAL_RGN_GopGwinAlphaConfig_t;

typedef struct
{
    MHAL_RGN_GopBlendType_e eBlendType;
    MS_U16 u16PlaneAlpha;
} MHAL_RGN_GopBlendConfig_t;

typedef struct
{
    MS_U32 u32GwinId;
    MHAL_RGN_GopGwinArgb1555AlpahType_e eAlphaType;
    MS_U8 u8AlphaVal;
} MHAL_RGN_GopGwinArgb1555AlphaConfig_t;

typedef struct
{
    MS_BOOL bHalfBlock;
    MS_BOOL bBlockSplit;
    MS_BOOL bColorTransform;
    MHAL_RGN_GopPixelFormat_e ePixelFmt;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHAL_RGN_IfcdAttrConfig_t;

typedef struct
{
    MS_PHY phyHeaderAddr;
    MS_PHY phyImiAddr;
} MHAL_RGN_IfcdBufferConfig_t;

typedef struct
{
    MS_BOOL bEn;
} MHAL_RGN_IfcdOnOffConfig_t;

typedef struct
{
    MS_U8 u8Idx;
    MS_U8 u8GroupId;
    MHAL_RGN_YUVPaletteEntry_t stEntry;
} MHAL_RGN_MffPaletteConfig_t;

typedef struct
{
    MS_PHY phyAddr;
    MHAL_RGN_MffMapBlockSize_e eBlockSize;
    MS_BOOL bEn;
} MHAL_RGN_MffMapConfig_t;

typedef struct
{
    MS_U16 u16WinId;
    MS_U8 u8GroupId;
    MS_BOOL bEn;
    MHAL_RGN_MffType_e eMffType;
    MHAL_RGN_MffColorMode_e eColorMode;
    union
    {
        MS_U8 u8PaletteIdx;
        MS_U32 u32Color;
    };
    MI_U16 u16BorderSize;
    MHAL_RGN_MffBlockSize_e eBlockSize;
    MHAL_RGN_AreaType_e eAreaType;
    union
    {
        MHAL_RGN_WindowLineConfig_t stLine;
        MHAL_RGN_WindowConfig_t stRect;
    };
} MHAL_RGN_MffWindowConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MS_BOOL bEnPreRead;
    MS_U8 u8ThresholdHigh;
    MS_U8 u8ThresholdLow;
    MHAL_RGN_ColorInvertCalMode_e eCalMode;
    MHAL_RGN_ColorInvertStorageMode_e eStorageMode;
    MHAL_RGN_ColorInvertBlockSize_e eBlockSizeH;
    MHAL_RGN_ColorInvertBlockSize_e eBlockSizeV;
    MS_PHY phyRAddr;
    MS_PHY phyWAddr;
} MHAL_RGN_ColorInvertConfig_t;

struct MHAL_RGN_InternalApis_s
{
    MS_U32 (*fpGetDebugLevel)(void);
    void (*fpSetDebugLevel)(MS_U32);
    MS_S32 (*fpGetChipCapOps)(MHAL_RGN_ChipCapOps_t *);
    MS_S32 (*fpCreate)(const MHAL_RGN_DevAttr_t *, void **);
    MS_S32 (*fpDestory)(const void *);
    MS_S32 (*fpActive)(const void *);
    MS_S32 (*fpDeactive)(const void *);
    MS_S32 (*fpReset)(const void *);
    MS_S32 (*fpSetCmdq)(const void *, const MHAL_RGN_CmdqConfig_t *);
    MS_S32 (*fpResume)(const void *);
    MS_S32 (*fpSuspend)(const void *);
    MS_S32 (*fpSetResolution)(const char *, const MHAL_RGN_ResolutionConfig_t *);
    MS_S32 (*fpProcess)(const void *);
    MS_S32 (*fpGopSetPalette)(const void *, const MHAL_RGN_GopPaletteConfig_t *);
    MS_S32 (*fpGopSetPaletteTbl)(const void *, const MHAL_RGN_GopPaletteTblConfig_t *);
    MS_S32 (*fpGopSetBaseWindow)(const void *, const MHAL_RGN_GopStretchWinConfig_t *);
    MS_S32 (*fpGopSetColorKey)(const void *, const MHAL_RGN_GopColorKeyConfig_t *);
    MS_S32 (*fpGopSetAlphaZeroOpaque)(const void *, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *);
    MS_S32 (*fpGopSetOutputFormat)(const void *, const MHAL_RGN_GopOutputFmtConfig_t *);
    MS_S32 (*fpGopSetEncMode)(const void *, const MHAL_RGN_GopEncFormatConfig_t *);
    MS_S32 (*fpGopSetDest)(const void *, const MHAL_RGN_GopDestConfig_t *);
    MS_S32 (*fpGopGwinSetPixelFormat)(const void *, const MHAL_RGN_GopGwinPixelFmtConfig_t *);
    MS_S32 (*fpGopGwinSetPaletteIndex)(const void *, const MHAL_RGN_GopGwinPaletteIdxConfig_t *);
    MS_S32 (*fpGopGwinSetWindow)(const void *, const MHAL_RGN_GopGwinWinConfig_t *);
    MS_S32 (*fpGopGwinSetBuffer)(const void *, const MHAL_RGN_GopGwinBufferConfig_t *);
    MS_S32 (*fpGopGwinSetOnOff)(const void *, const MHAL_RGN_GopGwinOnOffConfig_t *);
    MS_S32 (*fpGopGwinSetAlphaType)(const void *, const MHAL_RGN_GopGwinAlphaConfig_t *);
    MS_S32 (*fpGopSetArgb1555AlphaVal)(const void *, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *);
    MS_S32 (*fpGopSetBlend)(const void *, const MHAL_RGN_GopBlendConfig_t *);
    MS_S32 (*fpMffSetInputResolution)(const void *, const MHAL_RGN_ResolutionConfig_t *);
    MS_S32 (*fpMffSetWindowBuffer)(const void *, const MHAL_RGN_BufferConfig_t *);
    MS_S32 (*fpMffCoverSetMap)(const void *, const MHAL_RGN_MffMapConfig_t *);
    MS_S32 (*fpMffSetPalette)(const void *, const MHAL_RGN_MffPaletteConfig_t *);
    MS_S32 (*fpMffSetWindow)(const void *, const MHAL_RGN_MffWindowConfig_t *);
    MS_S32 (*fpMffDisableAllWindow)(const void *, const MI_U8);
    MS_S32 (*fpColorInvertSetConfig)(const void *, const MHAL_RGN_ColorInvertConfig_t *);
    MS_S32 (*fpIfcdSetAttr)(const void *, const MHAL_RGN_IfcdAttrConfig_t *);
    MS_S32 (*fpIfcdSetBuffer)(const void *, const MHAL_RGN_IfcdBufferConfig_t *);
    MS_S32 (*fpIfcdSetOnOff)(const void *, const MHAL_RGN_IfcdOnOffConfig_t *);
    MS_BOOL (*fpGetMask)(void);
    void (*fpSetMask)(MS_BOOL);
};

typedef struct MHAL_RGN_InternalApis_s MHAL_RGN_InternalApis_t;

#endif
