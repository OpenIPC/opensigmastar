#ifndef _HAL_DISP_OUTPATH_IF_H_
#define _HAL_DISP_OUTPATH_IF_H_


#include "mi_common_datatype.h"
#include "mi_disp_impl_datatype.h"

void HAL_DISP_OUTPATH_SetOutputInterfaceDeInit(void *pCtx);

void HAL_DISP_OUTPATH_SetOutputInterfacePowerDown(void *pCtx);

void HAL_DISP_OUTPATH_OpSetUnifiedLpllConfig(void *pCtx);

void HAL_DISP_OUTPATH_SetPadDrivingLvl(MI_U32 u32PadMode, MI_U8 u8PadDrvngLvl);

void HAL_DISP_OUTPATH_LcdSetUnifiedPrototypeConfig(void *pCtx);

void HAL_DISP_OUTPATH_LcdSetUnifiedTimeGenConfig(void *pCtx);

void HAL_DISP_OUTPATH_LcdSetUnifiedPolarityConfig(void *pCtx);

void HAL_DISP_OUTPATH_LcdSetUnifiedSwapChnConfig(void *pCtx);

void HAL_DISP_OUTPATH_LcdSetUnifiedRgbDeltaMode(void *pCtx);

void HAL_DISP_OUTPATH_LpllSetSscEn(MI_U8 u8Val);

void HAL_DISP_OUTPATH_LpllSetSscConfigEx(MI_DISP_IMPL_MhalPnlUnifiedTgnSpreadSpectrumConfig_t *pstSscCfg);

void HAL_DISP_OUTPATH_SetTgenModeEn(MI_U8 u8Val);

void HAL_DISP_OUTPATH_ClrFrameSync(void);

void HAL_DISP_OUTPATH_GetFrameSyncStatus(MI_U8 *pu8LockStatus);

MI_U8 HAL_DISP_OUTPATH_LcdIrqIoCtl(void *pIoctlCfg);

MI_U8 HAL_DISP_OUTPATH_NotSupport(MI_U32 u32Line, MI_U8 *pfile, MI_U8 *pstr);

void HAL_DISP_OUTPATH_SetLcdRgbEn(MI_DISP_IMPL_MhalPnlScanMode_e eScanMd, MI_U16 u16Val);

void HAL_DISP_OUTPATH_SetTgenExtHsEn(MI_U16 u16Val, void *pCtx);

void HAL_DISP_OUTPATH_ConfigFrameSync(MI_DISP_IMPL_MhalFrmSyncSrc_e eFrmSync_Src);

#endif
