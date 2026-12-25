#ifndef _ISP_SIGMA3A_EXT_H_
#define _ISP_SIGMA3A_EXT_H_

#include "isp/mi_isp_datatype.h"

typedef struct
{
    MI_U32 u32Dir;
    MI_ISP_IQApiHeader_t stApiHeader;
    void *pData;
} MI_CUS3A_CtrlCmd_t;

#endif
