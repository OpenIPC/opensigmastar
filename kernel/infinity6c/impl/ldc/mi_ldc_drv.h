#ifndef _IMPL_LDC_MI_LDC_DRV_H_
#define _IMPL_LDC_MI_LDC_DRV_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_ldc_genbin.h"
#include "mi_ldc_impl_datatype.h"

MI_LDC_IMPL_ViewRes_t *MI_LDC_DRV_GetAndSetViewResByConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask);

MI_S32 MI_LDC_DRV_UpdateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_GENBIN_Bin_t *pstCfg, MI_U32 u32CfgNum, MI_BOOL bWorkRes);

MI_LDC_IMPL_ViewRes_t *MI_LDC_DRV_GetNewViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_U32 MI_LDC_DRV_UpdateViewResScore(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64Pts);

MI_S32 MI_LDC_DRV_InvalidateAllViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_DRV_RegisterIspCallBack(void);

MI_S32 MI_LDC_DRV_UnRegisterIspCallBack(void);

#endif
