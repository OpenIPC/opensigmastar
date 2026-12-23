#ifndef _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6C_INC_HAL_RGN_UTIL_H_
#define _MHAL_CHIP_COMMON_RGN_HAL_INFINITY6C_INC_HAL_RGN_UTIL_H_

#include <linux/types.h>

void HalRgnUtilWrite2Byte(u32 u32Reg, u16 u16Val, void *pCtx);

u16 HalRgnUtilRead2Byte(u32 u32Reg);

void HalRgnUtilWrite2ByteMsk(u32 u32Reg, u16 u16Val, u16 u16Mask, void *pCtx);

void HalRgnUtilWrite2ByteMskDirect(u32 u32Reg, u16 u16Val, u16 u16Mask);

void HalRgnUtilRegisterUpdate(void *pCtx);

#endif
