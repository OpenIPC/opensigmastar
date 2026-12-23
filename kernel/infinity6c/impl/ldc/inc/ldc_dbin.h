#ifndef _IMPL_LDC_INC_LDC_DBIN_H_
#define _IMPL_LDC_INC_LDC_DBIN_H_

#include "../mi_ldc_genbin.h"
#include "../mi_ldc_impl_datatype.h"
#include "mi_common_datatype.h"

typedef MI_HANDLE LDC_DBIN_Handle_t;

MI_S32 LDC_DBIN_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t *phandle, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam);

MI_S32 LDC_DBIN_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle);

MI_S32 LDC_DBIN_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle, MI_LDC_IMPL_ChnAttr_t *pstSetChnAttr, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen);

MI_S32 LDC_DBIN_GenBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle, MI_LDC_GENBIN_Param_t *pstParam, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum);

MI_S32 LDC_DBIN_FreeBins(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, LDC_DBIN_Handle_t handle, MI_LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum);

#endif
