#ifndef _MHAL_LDC_BIN_CFG_H_
#define _MHAL_LDC_BIN_CFG_H_

typedef unsigned char BOOL;

typedef enum
{
    MHAL_LDC_FLIP_MODE_NONE = 0,
    MHAL_LDC_FLIP_MODE_HORIZONTAL = 1,
    MHAL_LDC_FLIP_MODE_VERICAL = 2,
    MHAL_LDC_FLIP_MODE_HORIZONTAL_VERICAL = 3,
} MHAL_LDC_FLIP_MODE_E;

typedef enum
{
    MHAL_LDC_OP_MODE_2048PIX = 0,
    MHAL_LDC_OP_MODE_1024PIX = 1,
    MHAL_LDC_OP_MODE_512PIX = 2,
    MHAL_LDC_OP_MODE_256PIX = 3,
    MHAL_LDC_OP_MODE_128PIX = 4,
    MHAL_LDC_OP_MODE_NUM = 5,
} MHAL_LDC_OP_MODE_E;

typedef enum
{
    MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR = 0,
    MHAL_LDC_IMG_FMT_YUV420_PLANAR = 1,
    MHAL_LDC_IMG_FMT_NUM = 2,
} MHAL_LDC_IMG_FMT_E;

typedef struct __attribute__((packed))
{
    unsigned char u8XScale;
    unsigned char u8YScale;
} MHAL_LDC_SCALE_T;

typedef struct __attribute__((packed))
{
    unsigned char u8DeltaBaseX;
    unsigned char u8DeltaBaseY;
} MHAL_LDC_DELTA_T;

typedef struct __attribute__((packed))
{
    unsigned short u16Data;
} MHAL_LDC_POSITION_TBL_ENTRY_T;

typedef struct __attribute__((packed))
{
    short u16DeltaY;
    short u16DeltaX;
} MHAL_LDC_DELTA_TBL_ENTRY_T;

typedef struct __attribute__((packed))
{
    unsigned char u8LineSt;
    unsigned char u8LineLen;
} MHAL_LDC_MASK_TBL_ENTRY_T;

typedef struct __attribute__((packed))
{
    unsigned short u16StartX;
    unsigned short u16StartY;
    unsigned short u16Width;
    unsigned short u16Height;
} MHAL_LDC_IMAGE_DESC_T;

typedef struct __attribute__((packed))
{
    MHAL_LDC_IMAGE_DESC_T stInBlock;
    MHAL_LDC_IMAGE_DESC_T stOutBlock;
    MHAL_LDC_IMAGE_DESC_T stSclBlock;
    MHAL_LDC_SCALE_T stScale;
    MHAL_LDC_DELTA_T stDeltaBase;
    BOOL bOutCropEn;
    MHAL_LDC_POSITION_TBL_ENTRY_T stPosXTbl[42];
    MHAL_LDC_POSITION_TBL_ENTRY_T stXPosTablePadding[6];
    MHAL_LDC_POSITION_TBL_ENTRY_T stPosYTbl[32];
    MHAL_LDC_DELTA_TBL_ENTRY_T stDeltaTbl[1344];
    MHAL_LDC_MASK_TBL_ENTRY_T stMaskTbl[128];
} MHAL_LDC_BLK_CONFIG_T;

typedef struct __attribute__((packed))
{
    unsigned int u32Id;
    unsigned int u32NumRuns;
    MHAL_LDC_IMG_FMT_E eImgFmt;
    MHAL_LDC_OP_MODE_E eOpMode;
    MHAL_LDC_FLIP_MODE_E eFlipMode;
    MHAL_LDC_IMAGE_DESC_T stLdcInImage;
    MHAL_LDC_IMAGE_DESC_T stLdcOutImage;
    MHAL_LDC_IMAGE_DESC_T stSclOutImage;
} MHAL_LDC_HEADER_T;

struct _MHAL_MI_LDC_BIN_header_T
{
    short mode;
    char dummy[14];
};

typedef struct __attribute__((packed)) _MHAL_MI_LDC_BIN_header_T MHAL_MI_LDC_BIN_header_T;

#endif
