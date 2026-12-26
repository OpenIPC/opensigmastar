#ifndef _MI_RGN_BUFQ_H_
#define _MI_RGN_BUFQ_H_

typedef struct mi_rgn_BufListHeadData_s mi_rgn_BufListHeadData_t;

#include "mi_common_datatype.h"
#include "mi_rgn_datatype_internal.h"

mi_rgn_BufListHeadData_t *MI_RGN_BUFQ_CreateBufListHead(mi_rgn_BufType_e eType, MI_U16 u16GetDepth, MI_U16 u16MaxCanvasNum);

mi_rgn_BufListHeadData_t *MI_RGN_BUFQ_MoveBufListHead(mi_rgn_BufListHeadData_t *pstDstBufLhd, mi_rgn_BufListHeadData_t *pstSrcBufLhd);

void MI_RGN_BUFQ_DestroyBufListHead(mi_rgn_BufListHeadData_t *pstBufLhd);

MI_S32 MI_RGN_BUFQ_SetEnv(void);

MI_S32 MI_RGN_BUFQ_Rmmod(void);

#endif
