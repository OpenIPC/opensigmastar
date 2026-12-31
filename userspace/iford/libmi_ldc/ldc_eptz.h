#ifndef _LDC_EPTZ_H_
#define _LDC_EPTZ_H_

#include "ldc_genbin.h"

typedef MI_VIRT LDC_EPTZ_Handle_t;

MI_S32 LDC_EPTZ_Init(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t *phandle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam);

MI_S32 LDC_EPTZ_DeInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle);

MI_S32 LDC_EPTZ_UpdateCfg(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen);

MI_S32 LDC_EPTZ_GenBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum);

MI_S32 LDC_EPTZ_FreeBins(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum);

MI_S32 LDC_EPTZ_MapBorderInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t phandle);

MI_S32 LDC_EPTZ_MapBorderDeInit(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle);

MI_S32 LDC_EPTZ_GetMapBorderSize(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, MI_U32 u32RegionId, MI_U32 *pu32MapBorderSize);

MI_S32 LDC_EPTZ_GenMapBorderData(mi_ldc_ChnInfo_t *pstChnInfo, LDC_EPTZ_Handle_t handle, MI_U32 u32RegionId, MI_LDC_Point_t *pMapBorderData);

MI_S32 LDC_EPTZ_GetBoundaryParam(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT phandle, MI_LDC_BoundaryParam_t *pstBoundaryParam);

#endif
