#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_IRQ_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_IRQ_H_

#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_st.h"
#include "drv_scl_irq_st.h"

unsigned char DrvSclIrqGetActiveBuf(HalVpeDmaPort_e enPortId, long long unsigned int *pu64PhyAddr);

unsigned char DrvSclIrqGetPortActive(HalSclIrqEnableType_e enIsrType, HalVpeDmaPort_e enPortId);

HalSclIrqEnableType_e DrvSclIrqGetIsrType(HalVpeDmaPort_e enPortId);

void DrvSclIrqSetSclInts(HalSclIrqEnableType_e enIsrType, DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time);

DrvSclIrqStatistic_t *DrvSclIrqGetSclInts(HalSclIrqEnableType_e enIsrType);

unsigned char DrvSclIrqGetIsBlankingRegion(HalSclIrqEnableType_e enIsrType);

unsigned char DrvSclIrqInit(void);

unsigned char DrvSclIrqExit(void);

unsigned char DrvSclIrqEnableIrq(HalSclIrqEnableType_e enIsrType);

void DrvSclIrqDisableIrq(HalSclIrqEnableType_e enIsrType);

void DrvSclIrqSetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType, HalSclIrqEnableMode_e enIsrEnMode);

HalSclIrqEnableMode_e DrvSclIrqGetSclIsrOpenMode(HalSclIrqEnableType_e enIsrType);

DrvSclIrqScIntsType_e DrvSclIrqIsrHandler(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Time);

unsigned char DrvSclIrqGetIsCMDQIdle(HalSclIrqEnableType_e enIsrType);

void DrvSclIrqSetCMDQIdle(HalSclIrqEnableType_e enIsrType, unsigned char bIdle);

#endif
