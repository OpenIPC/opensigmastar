#ifndef _MI_EPTZ_IMPL_H_
#define _MI_EPTZ_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_internal.h"

void mi_ldc_bin_Debug(const MI_LDC_BIN_Config_t *pLdcbin, MI_S32 s32Size, MI_SYS_DEBUG_HANDLE_t *handle);

void mi_ldc_eptz_Debug(mi_eptz_para *pstEptzPara, MI_SYS_DEBUG_HANDLE_t *handle);

void *mi_ldc_AllocEptzCfg(void *pConfigAddr, MI_U32 u32ConfigSize);

void mi_ldc_FreeEptzCfg(void *pConfigAddr, MI_U32 u32ConfigSize);

MI_S32 mi_ldc_eptz_getAlignInfo(mi_eptz_para *pstEptzPara, MI_U16 *pu16AlignW, MI_U16 *pu16AlignH);

MI_BOOL mi_ldc_eptz_need_construct(mi_eptz_para *pstOldPara, mi_eptz_para *pstNewPara);

MI_S32 mi_ldc_eptz_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 mi_ldc_eptz_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 mi_ldc_eptz_UpdateCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 mi_ldc_eptz_GetBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_AlgoParam_t *pstParam, MI_LDC_Config_t **ppstCfg);

MI_S32 mi_ldc_eptz_PutBin(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_Config_t **ppstCfg, MI_S32 s32CfgNum);

#endif
