#ifndef _IMPL_DIVP_MI_DIVP_IMPL_H_
#define _IMPL_DIVP_MI_DIVP_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_divp_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 mi_divp_Init(void);

MI_S32 mi_divp_DeInit(void);

MI_S32 mi_divp_Alloc(MI_U8 *pu8MMAHeapName, MI_U32 u32Size, MI_U64 *pu64Addr);

MI_S32 mi_divp_Free(MI_U64 u64Addr);

MI_S32 MI_IMPL_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);

MI_S32 MI_IMPL_DIVP_DestroyChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_IMPL_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);

MI_S32 MI_IMPL_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);

MI_S32 MI_IMPL_DIVP_StartChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_IMPL_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_IMPL_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_IMPL_DIVP_StopChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_IMPL_DIVP_RefreshChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_IMPL_DIVP_StretchBuf(MI_DIVP_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_DIVP_DirectBuf_t *pstDstBuf);

#endif
