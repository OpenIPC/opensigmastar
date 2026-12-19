#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_DEBUG_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_DEBUG_H_

#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_st.h"
#include "drv_scl_irq_st.h"

typedef enum
{
    E_DRV_SCLDEBUG_PATGEN_STATIC = 0,
    E_DRV_SCLDEBUG_PATGEN_DYNAMIC = 1,
    E_DRV_SCLDEBUG_PATGEN_TYPE = 2,
} DrvSclDebugPatgenType_e;

typedef enum
{
    E_DRV_SCLDEBUG_PATGEN_ALL = 0,
    E_DRV_SCLDEBUG_PATGEN_INST = 1,
    E_DRV_SCLDEBUG_PATGEN_GROUP = 2,
} DrvSclDebugPatgenGroup_e;

typedef enum
{
    E_DRV_SCLDEBUG_PATGEN_Depend = 0,
    E_DRV_SCLDEBUG_PATGEN_Independ = 1,
    E_DRV_SCLDEBUG_PATGEN_TGEN = 2,
} DrvSclDebugPatgenTgen_e;

typedef struct
{
    unsigned char bEn;
    DrvSclDebugPatgenType_e enType;
    DrvSclDebugPatgenGroup_e enGroup;
    DrvSclDebugPatgenTgen_e enTgen;
    void *pvCtx;
} DrvSclDebugPatgen_t;

void DrvSclDebugGetHvspSramDataBuffer(unsigned char *pHvspMod, unsigned char *pHvspId, void **ppvBuf, unsigned char u8bHtbl);

void DrvSclDebugDumpHvspSramData(unsigned char *pHvspMod, unsigned char *pHvspId);

void DrvSclDebugSetDbgInst(unsigned char u8Inst);

void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType);

void DrvSclDebugInit(void);

void DrvSclDebugSetFclk1ClockRate(unsigned int u32SclFclk);

unsigned int DrvSclDebugGetSupportFclk1ClockNum(void);

void DrvSclDebugShowAllFclk1Clock(void);

void DrvSclDebugSetPatgenEx(const unsigned char *buf);

unsigned int DrvSclDebugStatisticShow(unsigned char *buf);

unsigned int DrvSclDebugInstStatisticShow(unsigned char *buf);

unsigned int DrvSclDebugProcShow(unsigned char *buf);

void DrvSclDebugSetMsgDbgLevel(unsigned char *ps8DbgType, unsigned int u32Level);

unsigned int DrvSclDebugGetMsgDbgLevel(unsigned char *buf);

unsigned int DrvSclDebugFuncShow(unsigned char *buf);

void DrvSclDebugFuncEnable(unsigned char *ps8FuncType, unsigned char bEnable);

void DrvSclIrqGetFps(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId, unsigned char bHW, unsigned int *pu32Fps, unsigned int *pu32FpsFloat);

unsigned int DrvSclIrqGetProcessHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);

unsigned int DrvSclIrqGetProcessDiffDoneHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);

void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);

void HalSclHwSetFclk1Clock(unsigned int u32Clk);

unsigned int HalSclHwGetDefaultFclk1Clock(unsigned int u32IsOD, unsigned int *pu32DefClkIdx);

unsigned int HalSclHwGetFclk1ClockRateByIdx(unsigned int u32Idx);

unsigned int HalSclHwGetSupportFclk1ClockNum(void);

void HalSclHwShowAllFclk1Clock(void);

#endif
