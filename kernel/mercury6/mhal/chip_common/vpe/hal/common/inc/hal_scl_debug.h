#ifndef _CHIP_COMMON_VPE_HAL_COMMON_INC_HAL_SCL_DEBUG_H_
#define _CHIP_COMMON_VPE_HAL_COMMON_INC_HAL_SCL_DEBUG_H_

#include "../../mercury6/scl/inc/hal_scl_st.h"

short unsigned int HalSclDebugGetCropV(HalVpeDmaPort_e enPortId);

short unsigned int HalSclDebugGetCropH(HalVpeDmaPort_e enPortId);

short unsigned int HalSclDebugGetDmaV(HalVpeDmaPort_e enPortId);

HalSclFuncType_e HalSclDebugFuncParser(unsigned char *ps8FuncType);

unsigned char HalSclDebugFuncExec(HalSclFuncType_e enFuncType, unsigned char bEnable);

void HalSclGetHvspSramDataBuffer(unsigned char u8bUp, short unsigned int u16off, void **ppvBuf, unsigned char u8bHtbl);

#endif
