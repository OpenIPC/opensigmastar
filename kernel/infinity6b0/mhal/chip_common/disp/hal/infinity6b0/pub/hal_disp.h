#ifndef _MHAL_CHIP_COMMON_DISP_HAL_INFINITY6B0_PUB_HAL_DISP_H_
#define _MHAL_CHIP_COMMON_DISP_HAL_INFINITY6B0_PUB_HAL_DISP_H_

#include "../../pub/hal_disp_st.h"

typedef struct
{
} HalDispHwContain_t;

void HalDispSetY2RMatrix(void);

void HalDispSetOutputWidth(short unsigned int u16Val);

void HalDispSetOutputHeight(short unsigned int u16Val);

void HalDispSetBaseAddr(long unsigned int u32YBase, long unsigned int u32CBase, short unsigned int u16FrameIdx);

void HalDispSetOutPutOnOff(unsigned char bEn);

void HalDispSetColorFormat(HalDispPixelFormat_e enPixeFmt);

void HalDipSetBaseNum(short unsigned int u16BaseNum);

#endif
