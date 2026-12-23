#ifndef _IMPL_LDC_INC_MI_LDC_BIN_CFG_H_
#define _IMPL_LDC_INC_MI_LDC_BIN_CFG_H_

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
    MI_LDC_BIN_PositionTblEntery_t stPosXTbl[42] __attribute__((aligned(32)));
    MI_LDC_BIN_PositionTblEntery_t stXPosTablePadding[6];
    MI_LDC_BIN_PositionTblEntery_t stPosYTbl[32];
    MI_LDC_BIN_DeltaTblEntay_t stDeltaTbl[1344];
    MI_LDC_BIN_MaskTblEntery_t stMaskTbl[128];
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_BlkConfig_s MI_LDC_BIN_BlkConfig_t;

struct MI_LDC_BIN_PreHeader_s
{
    short int mode;
    char dummy[14];
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_PreHeader_s MI_LDC_BIN_PreHeader_t;

struct MI_LDC_BIN_Header_s
{
    MI_LDC_BIN_PreHeader_t stPreHeader __attribute__((aligned(32)));
    MI_U32 u32Id;
    MI_U32 u32NumRuns;
    MI_LDC_BIN_ImgFmt_e eImgFmt;
    MI_LDC_BIN_OpMode_e eOpMode;
    MI_LDC_BIN_FlipMode_e eFlipMode;
    MI_LDC_BIN_ImageDesc_t stLdcInputImage;
    MI_LDC_BIN_ImageDesc_t stLdcOutputImage;
    MI_LDC_BIN_ImageDesc_t stSclOutImage;
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_Header_s MI_LDC_BIN_Header_t;

struct MI_LDC_BIN_MapXy_s
{
    MI_LDC_BIN_Header_t stHeader __attribute__((aligned(32)));
    MI_LDC_BIN_BlkConfig_t stBlkConf[0] __attribute__((aligned(32)));
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_MapXy_s MI_LDC_BIN_MapXy_t;

struct MI_LDC_MapX_header_s
{
    MI_U32 u32CropImage_w;
    MI_U32 u32CropImage_h;
    MI_U32 u32LdcImage_w;
    MI_U32 u32LdcImage_h;
    MI_U32 u32MapGridBits;
    MI_U32 u32MapFixPointBits;
} __attribute__((aligned(32)));

typedef struct MI_LDC_MapX_header_s MI_LDC_MapX_header_t;

struct MI_LDC_BIN_MapX_s
{
    MI_LDC_MapX_header_t stHeader __attribute__((aligned(32)));
    MI_U16 u16DeltaMapX[0];
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_MapX_s MI_LDC_BIN_MapX_t;

struct MI_LDC_BIN_Config_s
{
    union
    {
        MI_LDC_BIN_MapXy_t stMapXy __attribute__((aligned(32)));
        MI_LDC_BIN_MapX_t stMapX __attribute__((aligned(32)));
    } __attribute__((aligned(32))) __attribute__((aligned(32)));
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_Config_s MI_LDC_BIN_Config_t;

#endif
