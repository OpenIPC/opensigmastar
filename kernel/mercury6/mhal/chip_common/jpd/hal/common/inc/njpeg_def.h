#ifndef _CHIP_COMMON_JPD_HAL_COMMON_INC_NJPEG_DEF_H_
#define _CHIP_COMMON_JPD_HAL_COMMON_INC_NJPEG_DEF_H_

#include "../../../../../include/common/mhal_common.h"

typedef enum
{
    E_NJPD00_NONE = 0,
    E_NJPD01_TABLE_READ_WRITE = 1,
    E_NJPD13_ROI = 2,
    E_NJPD17_OBUF_OUTPUT_FORMAT_YC_SWAP = 3,
    E_NJPD17_OBUF_OUTPUT_FORMAT_UV_SWAP = 4,
    E_NJPD17_OBUF_OUTPUT_FORMAT_UV_7BIT = 5,
    E_NJPD17_OBUF_OUTPUT_FORMAT_UV_MSB = 6,
    E_NJPD18_IBUF_BURST_LENGTH = 7,
    E_NJPD21_NO_RESET_TABLE = 8,
    E_NJPD23_WRITE_PROTECT = 9,
    E_NJPD25_DOWNSCALE_1_2 = 10,
    E_NJPD25_DOWNSCALE_1_4 = 11,
    E_NJPD25_DOWNSCALE_1_8 = 12,
    E_NJPD26_IMI_RING = 13,
    E_NJPD27_EMI_RING = 14,
} NJPD_VerificationMode;

typedef enum
{
    E_NJPD_MIU_LAST_Z_PATCH = 0,
    E_NJPD_EAGLE_SW_PATCH = 1,
    E_NJPD_EIFFEL_REDUCE_CLK = 2,
} NJPD_PATCH_INDEX;

typedef struct
{
    MS_S16 s16Value[64];
    MS_BOOL bValid;
} JPEG_QuantTbl;

typedef struct
{
    MS_U8 u8Huff_num[17];
    MS_U8 u8Huff_val[256];
    MS_U8 u8Symbol[17];
    MS_U16 u16Code[17];
    MS_U8 u8Valid[17];
    MS_U8 u8SymbolCnt;
    MS_BOOL bValid;
} JPEG_HuffInfo;

typedef struct
{
    MS_S16 s16Look_up[256];
    MS_S16 s16Tree[512];
    MS_U8 u8Code_size[256];
} JPEG_HuffTbl;

#endif
