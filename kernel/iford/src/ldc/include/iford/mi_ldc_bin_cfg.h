#ifndef _INTERFACE_INCLUDE_LDC_IFORD_MI_LDC_BIN_CFG_H_
#define _INTERFACE_INCLUDE_LDC_IFORD_MI_LDC_BIN_CFG_H_

#include "mi_common_datatype.h"

struct MI_LDC_BIN_Delta_s
{
    MI_U8 u8DeltaBaseX;
    MI_U8 u8DeltaBaseY;
};

typedef struct MI_LDC_BIN_Delta_s MI_LDC_Delta_t;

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

struct MI_LDC_DeltaTblDesc_s
{
    unsigned int u32DeltaOffset;
    unsigned int u32DeltaSize;
};

typedef struct MI_LDC_DeltaTblDesc_s MI_LDC_DeltaTblDesc_t;

struct MI_LDC_MaskTblDesc_s
{
    unsigned int u32MaskOffset;
    unsigned int u32MaskSize;
};

typedef struct MI_LDC_MaskTblDesc_s MI_LDC_MaskTblDesc_t;

struct MI_LDC_BIN_BlkConfig_s
{
    MI_LDC_BIN_ImageDesc_t stInBlock;
    MI_LDC_BIN_ImageDesc_t stOutBlock;
    union
    {
        MI_LDC_BIN_ImageDesc_t stSclBlock;
        MI_LDC_BIN_ImageDesc_t stOverlapBlock;
    };
    MI_LDC_Delta_t stDeltaBase;
    MI_LDC_DeltaTblDesc_t stDeltaDesc;
    MI_LDC_MaskTblDesc_t stMaskDesc;
    MI_U32 u32MinInputLineNum;
    MI_U32 u32MinOutputLineNum;
    union
    {
        MI_U8 u8IsThisRowLastTile;
        MI_U8 u8DirectInv;
    };
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_BlkConfig_s MI_LDC_BIN_BlkConfig_t;

struct MI_LDC_BIN_PreHeader_s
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

typedef struct MI_LDC_BIN_PreHeader_s MI_LDC_BIN_PreHeader_t;

struct MI_LDC_BIN_Header_s
{
    MI_LDC_BIN_PreHeader_t stPreHeader __attribute__((aligned(32)));
    MI_U32 u32Id;
    MI_U32 u32NumRuns;
    MI_LDC_BIN_ImageDesc_t stLdcInputImage;
    MI_LDC_BIN_ImageDesc_t stLdcOutputImage;
    union
    {
        MI_LDC_BIN_ImageDesc_t stSclOutImage;
        MI_LDC_BIN_ImageDesc_t stOverlapImage;
    };
    MI_U8 u8NeedSplit;
    MI_U16 u16SplitPos;
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_Header_s MI_LDC_BIN_Header_t;

struct MI_LDC_BIN_Config_s
{
    MI_LDC_BIN_Header_t stHeader __attribute__((aligned(32)));
    MI_LDC_BIN_BlkConfig_t stBlkConf[0] __attribute__((aligned(32)));
    MI_LDC_BIN_DeltaTblEntay_t stDeltaTbl[2688];
    MI_LDC_BIN_MaskTblEntery_t stMaskTbl[128];
} __attribute__((aligned(32)));

typedef struct MI_LDC_BIN_Config_s MI_LDC_BIN_Config_t;

#endif
