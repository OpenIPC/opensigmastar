#ifndef ISP_SIGMA3A_EXT_H
#define ISP_SIGMA3A_EXT_H

#include "mi_common_datatype.h"
#include "mi_vpe_datatype.h"

typedef struct
{
    MI_U32 u32Dir;
    MI_VPE_IspApiHeader_t stApiHeader;
    void *pData;
} MI_CUS3A_CtrlCmd_t;

#endif
