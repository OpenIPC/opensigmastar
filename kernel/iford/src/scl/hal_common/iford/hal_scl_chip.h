#ifndef _IMPL_SCL_HAL_COMMON_IFORD_HAL_SCL_CHIP_H_
#define _IMPL_SCL_HAL_COMMON_IFORD_HAL_SCL_CHIP_H_

#include "../../mi_scl_impl_datatype.h"
#include "../mhal_vpe.h"
#include "hal_scl_utility.h"
#include "mi_common_datatype.h"

MI_BOOL HAL_SCL_CHIP_Check2LVScalingdownCfg(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_UpdateHvspSramTbl(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_MirFlip(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes);

void HAL_SCL_CHIP_Dma(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_Size(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_Process(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_BOOL bRegFlip);

void HAL_SCL_CHIP_CreateChannel(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_WaitCmdqIdle(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_HwClose(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_WaitDone(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_GetQpHistogram(MHalVpeDmaPort_e enPortId, MI_U32 *pu32QpHistogram);

void HAL_SCL_CHIP_SetFclkGate(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_McgEnCltr(MI_BOOL bEn, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_ModuResParamCfg(void);

void HAL_SCL_CHIP_HwInit(void);

void HAL_SCL_CHIP_HwDeinit(void);

void HAL_SCL_CHIP_SetPatGen(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg);

void HAL_SCL_CHIP_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt);

void HAL_SCL_CHIP_ClearScl2JpeLineCnt(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_GetMultiRingHwInfo(MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo);

void HAL_SCL_CHIP_DvFifoClear(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_DvFifoEmpty(MHalVpeDmaPort_e enPortId);

void HAL_SCL_CHIP_DvFifoPop(MHalVpeDmaPort_e enPortId);

MI_U16 HAL_SCL_CHIP_DvFifoRead(MHalVpeDmaPort_e enPortId);

void HAL_SCL_CHIP_DvFifoWrite(MI_U16 u16FrameIndex, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd);

#endif
