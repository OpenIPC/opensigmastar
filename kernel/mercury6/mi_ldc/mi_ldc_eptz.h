#ifndef _MI_LDC_EPTZ_H_
#define _MI_LDC_EPTZ_H_

#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_internal.h"

MI_S32 MI_LDC_EPTZ_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr, MI_LDC_IMPL_AlgoParam_t *pstParam, MI_LDC_IMPL_MmaBuf_t **ppstCfg, MI_BOOL *pbUpdateScreen);

MI_S32 MI_LDC_EPTZ_FreeCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_EPTZ_GetBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr, MI_LDC_IMPL_ViewConfig_t *pstViewCfg, MI_LDC_IMPL_AlgoParam_t *pstParam, MI_LDC_IMPL_MmaBuf_t **ppstCfg);

MI_S32 MI_LDC_EPTZ_PutBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t **ppstCfg, MI_S32 s32CfgNum);

void MI_LDC_EPTZ_Debug(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_SYS_DEBUG_HANDLE_t *handle);

#endif
