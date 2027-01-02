#ifndef _ISP_SIGMA3A_EXT_H_
#define _ISP_SIGMA3A_EXT_H_

#include "mi_vpe_datatype.h"

typedef struct
{
    MI_U32 u32Dir;
    MI_VPE_IspApiHeader_t stApiHeader;
    void *pData;
} MI_CUS3A_CtrlCmd_t;

#endif
