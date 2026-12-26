#ifndef _HAL_SCL_CHIP_H_
#define _HAL_SCL_CHIP_H_

typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;
typedef struct MI_SCL_IMPL_GopDoctorCfg_s MI_SCL_IMPL_GopDoctorCfg_t;
typedef struct MI_SCL_IMPL_MultiRingInfoRes_s MI_SCL_IMPL_MultiRingInfoRes_t;
typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;

#include "cam_os_wrapper.h"
#include "hal_scl_utility.h"
#include "mhal_scl.h"
#include "mi_common_datatype.h"
#include "mi_scl_impl_datatype.h"
#include "mi_sys_datatype.h"

void HAL_SCL_CHIP_MirFlip(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes);

void HAL_SCL_CHIP_Dma(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_Size(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_Process(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_BOOL bRegFlip);

void HAL_SCL_CHIP_CreateChannel(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_WaitCmdqIdle(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_HwClose(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_WaitDone(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_ModuResDBGParamCfg(void);

void HAL_SCL_CHIP_ModuResParamCfg(void);

void HAL_SCL_CHIP_HwInit(void);

void HAL_SCL_CHIP_HwDeinit(void);

void HAL_SCL_CHIP_SetPatGen(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalSclPatgenConfig_t *pPtgenCfg);

void HAL_SCL_CHIP_ClearScl2JpeLineCnt(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_SetFclkGate(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_McgEnCltr(MI_BOOL bEn, MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_GetMultiRingHwInfo(MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo, MHalSclDmaPort_e enPortId);

MI_S32 HAL_SCL_CHIP_PtsSetFrameId(MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_S32 HAL_SCL_CHIP_PtsClr(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEn, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_PtsFifoEmpty(void);

MI_U32 HAL_SCL_CHIP_PtsGetCnt(void);

MI_U8 HAL_SCL_CHIP_PtsGetFrameId(void);

MI_S32 HAL_SCL_CHIP_PtsSetSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bCurRead, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_S32 HAL_SCL_CHIP_PtsEn(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bEn, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_PtsDeInit(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 HAL_SCL_CHIP_PtsPop(MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_S32 HAL_SCL_CHIP_PtsSetVencSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_U8 u8Index, MI_SCL_IMPL_PtsType_e ePtsType, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_QpHistogramFifoIsValid(MHalSclDmaPort_e enPortId);

void HAL_SCL_CHIP_GetQpHistogramFifoValue(MHalSclDmaPort_e enPortId, MI_U32 *pu32QpHistogram, MI_U8 *pu8FrameId);

void HAL_SCL_CHIP_QpHistogramFifoPush(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_SetPortClkEn(MHalSclDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_DvFifoClear(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd);

MI_BOOL HAL_SCL_CHIP_DvFifoEmpty(MHalSclDmaPort_e enPortId);

void HAL_SCL_CHIP_DvFifoPop(MHalSclDmaPort_e enPortId);

MI_U16 HAL_SCL_CHIP_DvFifoRead(MHalSclDmaPort_e enPortId);

void HAL_SCL_CHIP_DvFifoWrite(MI_U16 u16FrameIndex, MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_SetTrigger(MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_CmdqWriteDelay(MI_SCL_IMPL_ChnRes_t *pstCtx, u16 u16DelayTimeNs);

void HAL_SCL_CHIP_GetDdaHBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, MI_U16 u16Linebuf);

void HAL_SCL_CHIP_GetDdaVBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, MI_U16 u16Linebuf);

void HAL_SCL_CHIP_GetHspBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_GetVspBlockBaseCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

void HAL_SCL_CHIP_GetPlaneAlign(MI_SYS_PixelFormat_e enFormat, MI_U16 *pau16AddrAlign);

void HAL_SCL_CHIP_UpdateHvspSramTbl(MI_SCL_IMPL_ChnRes_t *pstCtx, MHalSclDmaPort_e enPortId, MI_U8 u8TblId, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_SetGopDoctorCfg(MI_SCL_IMPL_GopDoctorCfg_t *pstGopDoctorCfg);

MI_BOOL HAL_SCL_CHIP_IsInputBlockbase(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_BOOL HAL_SCL_CHIP_IsOutputBlockbase(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes);

void HAL_SCL_CHIP_BindMuxInit(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);

void HAL_SCL_CHIP_GetActiveBuf(MHalSclOutputBufferConfig_t *pstSclOutBuffConfig, MHalSclDmaPort_e enPortId);

void HAL_SCL_CHIP_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enInMode, MI_U16 *pu16ProcCnt);

void HAL_SCL_CHIP_SetPipeDebug(MI_SCL_IMPL_ChnRes_t *pstCtx, MHalSclDmaPort_e enPortId, MI_BOOL bEn);

MI_BOOL HAL_SCL_CHIP_GetPipeDebug(MI_SCL_IMPL_ChnRes_t *pstCtx, MHalSclDmaPort_e enPortId);

#endif
