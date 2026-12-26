#ifndef _IMPL_SCL_HAL_COMMON_IFADO_HAL_SCL_DIP_H_
#define _IMPL_SCL_HAL_COMMON_IFADO_HAL_SCL_DIP_H_

#include "../../mi_scl_impl_datatype.h"
#include "../mhal_vpe.h"
#include "hal_scl_utility.h"
#include "mi_common_datatype.h"

void HAL_SCL_DIP_SetDIPRTileReqNum(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_DIP_CheckSetDIPTileReqNum(MI_SYS_PixelFormat_e ePixel);

void HAL_SCL_DIP_SetDIPTileReqNum(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetHvspFilterTbl(MI_U16 u16Port, MI_U32 u32Type, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_CmdqIrqClear(void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_CmdqIrqMskEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_U8 HAL_SCL_DIP_GetIrqFlag(HAL_SCL_COMMON_InModeType_e enHalInMode);

MI_U16 HAL_SCL_DIP_GetIrqBit(HAL_SCL_COMMON_InModeType_e enHalInMode);

void HAL_SCL_DIP_SetIrqMask(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode);

void HAL_SCL_DIP_SetIrqClear(void);

void HAL_SCL_DIP_IrqDeInit(void);

void HAL_SCL_DIP_Reset(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetDIPInputSrc(MI_BOOL bRealtime, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_HwInit(void);

void HAL_SCL_DIP_SetHWIdleStatus(MI_BOOL bIdle, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_InitReportSetting(void);

void HAL_SCL_DIP_Init(void);

void HAL_SCL_DIP_SetDIPRCfg(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetDIPSetSize(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetDIPBufCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_DIP_CheckMirrorNeedUVSwap(MI_SYS_PixelFormat_e ePixel, MI_BOOL bMirror);

void HAL_SCL_DIP_SetDIPWCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetDIPCropCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_HvspSetModeYHo(MI_U32 u32Mode, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_HvspSetModeYVe(MI_U32 u32Mode, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_HvspSetVerticalScalingConfig(MI_BOOL bEn, MI_U32 u32Ratio, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_HvspSetHorizotnalScalingConfig(MI_BOOL bEn, MI_U32 u32Ratio, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetDIPHvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetMirrorCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_SetFlipCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_WDMATrigger(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_DIP_RDMATrigger(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

#endif
