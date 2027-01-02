#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_DEBUG_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_DEBUG_H_

#include "../../../hal/infinity6e/scl/inc/hal_scl_st.h"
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

typedef struct
{
    long unsigned int u32Addr;
    short unsigned int u16Data;
    short unsigned int u16Mask;
    unsigned char u8Inst;
} DrvSclDebugCmdReg_t;

void DrvSclDebugDumpHvspSramData(char *pHvspMod, char *pHvspId);

void DrvSclDebugSetDbgInst(unsigned char u8Inst);

void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType);

void DrvSclDebugInit(void);

void DrvSclDebugSetFclk1ClockRate(long unsigned int u32SclFclk);

long unsigned int DrvSclDebugGetSupportFclk1ClockNum(void);

void DrvSclDebugShowAllFclk1Clock(void);

void DrvSclDebugSetPatgenEx(const char *buf);

void DrvSclDebugSetReg(DrvSclDebugCmdReg_t *pstDebugCmdCfg);

long unsigned int DrvSclDebugStatisticShow(char *buf);

long unsigned int DrvSclDebugProcShow(char *buf);

void DrvSclDebugSetMsgDbgLevel(char *ps8DbgType, long unsigned int u32Level);

long unsigned int DrvSclDebugGetMsgDbgLevel(char *buf);

long unsigned int DrvSclDebugFuncShow(char *buf);

void DrvSclDebugFuncEnable(char *ps8FuncType, unsigned char bEnable);

long unsigned int DrvSclDebugRegShow(long unsigned int u32RegAddr, short unsigned int *pu16RegVal, unsigned char bAllbank);

void DrvSclIrqGetFps(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId, unsigned char bHW, long unsigned int *pu32Fps, long unsigned int *pu32FpsFloat);

long unsigned int DrvSclIrqGetProcessHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);

long unsigned int DrvSclIrqGetProcessDiffDoneHist(HalSclIrqEnableType_e enIsrType, DrvSclIrqProcessHistType_e enHistType);

void HalSclHwSetPatGenConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);

void HalSclHwSetFclk1Clock(long unsigned int u32Clk);

long unsigned int HalSclHwGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx);

long unsigned int HalSclHwGetFclk1ClockRateByIdx(long unsigned int u32Idx);

long unsigned int HalSclHwGetSupportFclk1ClockNum(void);

void HalSclHwShowAllFclk1Clock(void);

void HalSclSetRegisterForceByInst(HalSclHandlerConfig_t *pCtx, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

#endif
