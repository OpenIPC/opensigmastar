#ifndef _CHIP_COMMON_VPE_HAL_INFINITY6E_SCL_INC_HAL_SCL_IRQ_H_
#define _CHIP_COMMON_VPE_HAL_INFINITY6E_SCL_INC_HAL_SCL_IRQ_H_

#include "hal_scl_st.h"

void HalSclIrqExecHandle(void *pvCtxIn, HalExecIrqConfig_t *pstExec);

unsigned char HalSclIrqQueryInfo(void *pvCtxIn, HalQueryIrqConfig_t *pstQuery);

void HalSclIrqOnOffOthers(HalSclIrqScTopType_e enTopType, unsigned char bEn);

void HalSclIrqFlagCondition(HalSclIrqEnableType_e enIsrType, long long unsigned int *pu64Flag);

unsigned char HalSclIrqIsDvFlag(HalSclIrqEnableType_e enIsrType, long long unsigned int u64Flag);

void HalSclIrqInit(void);

void HalSclIrqSetSrcSelCtxByIsrType(HalSclIrqEnableType_e enIsrType, long unsigned int u32SrcSel);

short unsigned int HalSclIrqGetRtCmdqIrqCheckFrmEndBit(long unsigned int u32SrcSel);

short unsigned int HalSclIrqGetM2MCmdqIrqCheckFrmEndBit(long unsigned int u32SrcSel);

short unsigned int HalSclIrqGetRegVal(long unsigned int u32Reg);

void HalSclIrqSetReg(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

long long unsigned int HalSclIrqGetFlag(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ);

void HalSclIrqSetClear(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bClear);

void HalSclIrqSetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ, unsigned char bMask);

long long unsigned int HalSclIrqGetMask(HalSclIrqScTopType_e enTopType, long long unsigned int u64IRQ);

void HalSclIrqCmdqSetClear(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bClear);

void HalSclIrqCmdqSetMask(HalSclIrqCMDQType_e enCmdTopType, short unsigned int u16IRQ, unsigned char bMask);

#endif
