#ifndef _MHAL_LDC_BIN_CFG_H_
#define _MHAL_LDC_BIN_CFG_H_

typedef struct
{
    unsigned char u8DeltaBaseX;
    unsigned char u8DeltaBaseY;
} MHAL_LDC_DELTA_T;

typedef struct
{
    short int u16DeltaY;
    short int u16DeltaX;
} MHAL_LDC_DELTA_TBL_ENTRY_T;

typedef struct
{
    unsigned char u8LineSt;
    unsigned char u8LineLen;
} MHAL_LDC_MASK_TBL_ENTRY_T;

typedef struct
{
    short unsigned int u16StartX;
    short unsigned int u16StartY;
    short unsigned int u16Width;
    short unsigned int u16Height;
} MHAL_LDC_IMAGE_DESC_T;

typedef struct
{
    unsigned int u32Offset;
    unsigned int u32Size;
} MHAL_LDC_TBL_DESC_T;

typedef struct
{
    MHAL_LDC_IMAGE_DESC_T stInBlock;
    MHAL_LDC_IMAGE_DESC_T stOutBlock;
    MHAL_LDC_IMAGE_DESC_T stSclBlock;
    MHAL_LDC_DELTA_T stDeltaBase;
    MHAL_LDC_TBL_DESC_T stDeltaDesc;
    MHAL_LDC_TBL_DESC_T stMaskDesc;
    unsigned int u32MinInputLineNum;
    unsigned int u32MinOutputLineNum;
    unsigned char u8DirectInv;
} __attribute__((aligned(32))) MHAL_LDC_BLK_CONFIG_T;

typedef struct
{
    unsigned int u32Id;
    unsigned int u32NumRuns;
    MHAL_LDC_IMAGE_DESC_T stLdcInImage;
    MHAL_LDC_IMAGE_DESC_T stLdcOutImage;
    MHAL_LDC_IMAGE_DESC_T stSclOutImage;
    unsigned char u8NeedSplit;
    short unsigned int u16SplitPos;
} __attribute__((aligned(32))) MHAL_LDC_HEADER_T;

struct _MHAL_MI_LDC_BIN_header_T
{
    short int mode;
    short int table_mode;
    char ldc_eis_sel;
    char out_shift_mode;
    char connect_type;
    char snr_id;
    char src_mode;
    char mask_en;
    char dummy[7];
} __attribute__((aligned(32)));

typedef struct _MHAL_MI_LDC_BIN_header_T MHAL_MI_LDC_BIN_header_T;

#endif
