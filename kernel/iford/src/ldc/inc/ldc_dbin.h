#ifndef _IMPL_LDC_INC_LDC_DBIN_H_
#define _IMPL_LDC_INC_LDC_DBIN_H_

#include "mi_common_datatype.h"

struct LDC_DBIN_CfgBinHeader_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32BinType;
    MI_U32 u32BufSize;
    MI_U16 u16BinCount;
    MI_U16 u16BinIndex;
};

typedef struct LDC_DBIN_CfgBinHeader_s LDC_DBIN_CfgBinHeader_t;

#endif
