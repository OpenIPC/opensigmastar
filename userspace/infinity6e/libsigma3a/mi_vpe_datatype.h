#ifndef _MI_VPE_DATATYPE_H_
#define _MI_VPE_DATATYPE_H_

#include "mi_common_datatype.h"

struct MI_VPE_IspApiHeader_s
{
    MI_U32 u32HeadSize;
    MI_U32 u32DataLen;
    MI_U32 u32CtrlID;
    MI_U32 u32Channel;
    MI_S32 s32Ret;
};

typedef struct MI_VPE_IspApiHeader_s MI_VPE_IspApiHeader_t;

#endif
