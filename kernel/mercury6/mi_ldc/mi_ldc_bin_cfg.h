#ifndef _MI_LDC_BIN_CFG_H_
#define _MI_LDC_BIN_CFG_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_MI_LDC_FLIP_MODE_NONE = 0,
    E_MI_LDC_FLIP_MODE_HORIZONTAL = 1,
    E_MI_LDC_FLIP_MODE_VERICAL = 2,
    E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL = 3,
} MI_LDC_BIN_FlipMode_e;

typedef enum
{
    E_MI_LDC_IMG_FMT_YUV420_SEMI_PLANAR = 0,
    E_MI_LDC_IMG_FMT_NUM = 1,
} MI_LDC_BIN_ImgFmt_e;

typedef enum
{
    E_MI_LDC_OP_MODE_2048PIX = 0,
    E_MI_LDC_OP_MODE_1024PIX = 1,
    E_MI_LDC_OP_MODE_512PIX = 2,
    E_MI_LDC_OP_MODE_256PIX = 3,
    E_MI_LDC_OP_MODE_128PIX = 4,
    E_MI_LDC_OP_MODE_NUM = 5,
} MI_LDC_BIN_OpMode_e;

struct MI_LDC_BIN_Scale_s
{
    MI_U8 u8XScale;
    MI_U8 u8YScale;
};

typedef struct MI_LDC_BIN_Scale_s MI_LDC_BIN_Scale_t;

struct MI_LDC_BIN_Delta_s
{
    MI_U8 u8DeltaBaseX;
    MI_U8 u8DeltaBaseY;
};

typedef struct MI_LDC_BIN_Delta_s MI_LDC_Delta_t;

struct MI_LDC_BIN_PositionTblEntery_s
{
    MI_U16 u16Data;
};

typedef struct MI_LDC_BIN_PositionTblEntery_s MI_LDC_BIN_PositionTblEntery_t;

struct MI_LDC_BIN_DeltaTblEntay_s
{
    MI_S16 u16DeltaY;
    MI_S16 u16DeltaX;
};

typedef struct MI_LDC_BIN_DeltaTblEntay_s MI_LDC_BIN_DeltaTblEntay_t;

struct MI_LDC_BIN_MaskTblEntery_s
{
    MI_U8 u8LineSt;
    MI_U8 u8LineLen;
};

typedef struct MI_LDC_BIN_MaskTblEntery_s MI_LDC_BIN_MaskTblEntery_t;

struct MI_LDC_BIN_ImageDesc_s
{
    MI_U16 u16StartX;
    MI_U16 u16StartY;
    MI_U16 u16Width;
    MI_U16 u16Height;
};

typedef struct MI_LDC_BIN_ImageDesc_s MI_LDC_BIN_ImageDesc_t;

struct MI_LDC_BIN_BlkConfig_s
{
    MI_LDC_BIN_ImageDesc_t stInBlock;
    MI_LDC_BIN_ImageDesc_t stOutBlock;
    MI_LDC_BIN_ImageDesc_t stSclBlock;
    MI_LDC_BIN_Scale_t stScale;
    MI_LDC_Delta_t stDeltaBase;
    MI_BOOL bOutCropEn;
    MI_LDC_BIN_PositionTblEntery_t stPosXTbl[42] __attribute__((aligned(4)));
    MI_LDC_BIN_PositionTblEntery_t stXPosTablePadding[6];
    MI_LDC_BIN_PositionTblEntery_t stPosYTbl[32];
    MI_LDC_BIN_DeltaTblEntay_t stDeltaTbl[1344];
    MI_LDC_BIN_MaskTblEntery_t stMaskTbl[128];
};

typedef struct MI_LDC_BIN_BlkConfig_s MI_LDC_BIN_BlkConfig_t;

struct MI_LDC_BIN_PreHeader_s
{
    short int mode;
    char dummy[14];
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_PreHeader_s MI_LDC_BIN_PreHeader_t;

struct MI_LDC_BIN_Header_s
{
    MI_LDC_BIN_PreHeader_t stPreHeader;
    MI_U32 u32Id;
    MI_U32 u32NumRuns;
    MI_LDC_BIN_ImgFmt_e eImgFmt;
    MI_LDC_BIN_OpMode_e eOpMode;
    MI_LDC_BIN_FlipMode_e eFlipMode;
    MI_LDC_BIN_ImageDesc_t stLdcInputImage;
    MI_LDC_BIN_ImageDesc_t stLdcOutputImage;
    MI_LDC_BIN_ImageDesc_t stSclOutImage;
};

typedef struct MI_LDC_BIN_Header_s MI_LDC_BIN_Header_t;

struct MI_LDC_BIN_Config_s
{
    MI_LDC_BIN_Header_t stHeader;
    MI_LDC_BIN_BlkConfig_t stBlkConf[1];
};

typedef struct MI_LDC_BIN_Config_s MI_LDC_BIN_Config_t;

#define LDC_BLEND_MAP_WIDTH 32
#define LDC_BLEND_MAP_HEIGHT 42

typedef enum
{
    E_MI_LDC_BIN_BLEND_ALPHA = 0x200,
    E_MI_LDC_BIN_BLEND_MULTIBAND = 0x201,
} MI_LDC_BIN_BlendMode_e;

typedef struct
{
    MI_S32 s32X;
    MI_S32 s32Y;
    MI_S32 s32Width;
    MI_S32 s32Height;
} MI_LDC_BIN_BlendRect_t;

typedef struct
{
    MI_LDC_BIN_Header_t stHeader;
    MI_U32 u32BlockNum;
    MI_U32 u32OverlapNum;
    MI_LDC_BIN_BlendRect_t astBlock[23];
    MI_LDC_BIN_BlendRect_t astRect[11];
    MI_S32 s32AlphaWidth;
    MI_S32 s32MultibandWidth;
    MI_U32 au32Reserved0[9];
    MI_U32 u32CropWidth;
    MI_U32 u32CropHeight;
    MI_U32 au32Reserved1[3];
    MI_U8 au8Map[2][LDC_BLEND_MAP_HEIGHT * LDC_BLEND_MAP_WIDTH];
} MI_LDC_BIN_BlendConfig_t;

#endif
