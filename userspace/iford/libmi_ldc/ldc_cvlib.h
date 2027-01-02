#ifndef _LDC_CVLIB_H_
#define _LDC_CVLIB_H_

#include "ldc_genbin.h"

/* Not part of the chip's library: the modes that need them are refused before they are called */
#define LDC_CVLIB_API extern __attribute__((weak))

LDC_CVLIB_API MI_S32 LDC_CVLIB_Init(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT *phandle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam);

LDC_CVLIB_API MI_S32 LDC_CVLIB_DeInit(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle);

LDC_CVLIB_API MI_S32 LDC_CVLIB_UpdateCfg(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum, MI_BOOL *pbUpdateScreen);

LDC_CVLIB_API MI_S32 LDC_CVLIB_GenBins(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle, LDC_GENBIN_ChnAttr_t *pstSetChnAttr, LDC_GENBIN_Param_t *pstParam, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 *ps32CfgNum);

LDC_CVLIB_API MI_S32 LDC_CVLIB_FreeBins(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle, LDC_GENBIN_Bin_t **ppstCfg, MI_S32 s32CfgNum);

LDC_CVLIB_API MI_S32 LDC_CVLIB_GetDispMapSize(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle, MI_LDC_DispMapConf_t *pstMapConf, MI_LDC_DispMapSize_t *pstMapSize);

LDC_CVLIB_API MI_S32 LDC_CVLIB_GetDispMapInfo(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle, MI_LDC_DispMapConf_t *pstMapConf, MI_LDC_DispMapInfo_t *pstMapInfo);

LDC_CVLIB_API MI_S32 LDC_CVLIB_QueryMapPoint(mi_ldc_ChnInfo_t *pstChnInfo, MI_VIRT handle, MI_LDC_DispMapSize_t *pstMapSize, MI_LDC_DispMapInfo_t *pstMapInfo, MI_LDC_Point_t *pstOriPoint, MI_LDC_Point_t *pstMapPoint);

#endif
