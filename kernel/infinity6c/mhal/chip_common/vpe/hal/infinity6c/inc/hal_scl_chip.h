#ifndef _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6C_INC_HAL_SCL_CHIP_H_
#define _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6C_INC_HAL_SCL_CHIP_H_

#include "../../../drv/inc/hal_scl_ctx.h"
#include "../../../drv/pub/mhal_vpe.h"
#include "hal_scl_utility.h"
#include "mi_common_datatype.h"

void HAL_SCL_CHIP_MirFlip(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_Dma(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_Size(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_Process(HAL_SCL_CTX_Config_t *pstCtx, MI_BOOL bRegFlip);

void HAL_SCL_CHIP_CreateChannel(HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_WaitCmdqIdle(HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_HwClose(HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_WaitDone(MHalVpeWaitDoneType_e enWait, HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_GetQpHistogram(MHalVpeDmaPort_e enPortId, MI_U32 *pu32QpHistogram, HAL_SCL_CTX_Config_t *pstCtx);

void HAL_SCL_CHIP_HwInit(void);

void HAL_SCL_CHIP_HwDeinit(void);

void HAL_SCL_CHIP_SetPatGen(HAL_SCL_CTX_Config_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg);

void HAL_SCL_CHIP_GetHvspSramBuffer(MI_U16 u16Port, void **ppvBuf, MI_BOOL bH);

#endif
