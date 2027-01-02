#ifndef _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6B0_SCL_INC_HAL_SCL_IRQ_H_
#define _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6B0_SCL_INC_HAL_SCL_IRQ_H_

#include "hal_scl_st.h"

void HalSclIrqExecHandle(void *pCtx, HalExecIrqConfig_t *pstExec);

unsigned char HalSclIrqQueryInfo(void *pCtx, HalQueryIrqConfig_t *pstQuery);

void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enType, unsigned char bEn);

void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag);

unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag);

void HalSclIrqInit(void);

short unsigned int HalSclIrqGetRegVal(long unsigned int u32Reg);

void HalSclIrqSetReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalSclIrqSetMask(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ, unsigned char bMask);

long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);

void HalSclIrqSetClear(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ, unsigned char bEn);

long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enType, long long unsigned int u64IRQ);

void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ, unsigned char bMask);

void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enType, short unsigned int u16IRQ, unsigned char bEn);

#endif
