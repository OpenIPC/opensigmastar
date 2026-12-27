#ifndef _HAL_VIF_STA_H_
#define _HAL_VIF_STA_H_


#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "hal_vif_sta_datatype.h"
#include "reg_af0_common.h"
#include "reg_af1_common.h"

int HAL_VIF_GetStaBaseAddr(u32 pipeId, volatile reg_af0_common **ppAf0Addr, volatile reg_af1_common **ppAf1Addr);

int HAL_VIF_SetAeWinP3(VIF_Cus3aAeWin_t *pAeWin, const VIF_WindowRect_t *pRect, const VIF_WindowRect_t *pRectMax);

int HAL_VIF_SetAeWinEnP3(u8 bAeEnable);

int HAL_VIF_SetAeSrcP3(u8 src);

void HAL_VIF_SetStaResetP3(ISP_VIF_STA_TYPE_SEL sta_type);

void HAL_VIF_SetStaDisable(u8 wdmaid);

int HAL_VIF_SetAeWinP7(VIF_Cus3aAeWin_t *pAeWin, const VIF_WindowRect_t *pRect, const VIF_WindowRect_t *pRectMax);

int HAL_VIF_SetAeWinEnP7(u8 bAeEnable);

int HAL_VIF_SetAeSrcP7(u8 src);

int HAL_VIF_SetAfFilterAttrConfig(volatile reg_af0_common *pAf0Addr, volatile reg_af1_common *pAf1Addr, VifAfFilterAttr_t *paf_filter_attr);

int HAL_VIF_SetAfFilterSqConfig(volatile reg_af0_common *pAf0Addr, volatile reg_af1_common *pAf1Addr, VifAfFilterSq_t *paf_filtersq);

int HAL_VIF_SetAfBnrConfig(volatile reg_af0_common *pAf0Addr, VifAfBnr_t *pAfBNR);

int HAL_VIF_SetAfYParamConfig(volatile reg_af0_common *pAf0Addr, VifAfYParam_t *pAfYParam);

int HAL_VIF_SetAfPreFilterConfig(volatile reg_af1_common *pAf1Addr, VifAfPreFilter_t *pAfPreFilter);

int HAL_VIF_SetAfFirFilterConfig(volatile reg_af0_common *pAf0Addr, VifAfFirFilter_t *pAfFirFilter);

int HAL_VIF_SetAfYMapConfig(volatile reg_af1_common *pAf1Addr, VifAfYMap_t *pAfYMap);

int HAL_VIF_SetAfLdgConfig(volatile reg_af1_common *pAf1Addr, VifAfLdg_t *pData);

int HAL_VIF_SetAfPeakModeConfig(volatile reg_af1_common *pAf1Addr, VifAfPeakMode_t *pAfPeakMode);

int HAL_VIF_SetAfGModeConfig(volatile reg_af0_common *pAf0Addr, VifAfGMode_t *pAfGMode);

int HAL_VIF_SetAfWin(volatile reg_af0_common *pAf0Addr, VIF_Cus3aAfWin_t *pWin, VIF_WindowRect_t *pRect, u8 afSource, u8 gmode_en);

int HAL_VIF_SetIspAfStatsEn(volatile reg_af0_common *pAf0Addr, volatile reg_af1_common *pAf1Addr, u8 bAfEnable);

int HAL_VIF_SetIspAfSrc(volatile reg_af0_common *pAf0Addr, u8 src);

s32 HAL_VIF_IfMultiPushSet(VIF_MultiPush_t cfg);

int HAL_VIF_StaPipeSetForLinear(u32 pipe_id);

int HAL_VIF_StaPipeSetForHdr(u32 pipe_id);

int HAL_VIF_StaPipeSetForDefault(u32 pipe_id);

void HAL_VIF_SetStaWdmaClkEn(u8 en);

void HAL_VIF_SetIspStaBaseCfg(void);

#endif
