#ifndef _CHIP_COMMON_DISP_HAL_INFINITY6E_PUB_HAL_DISP_H_
#define _CHIP_COMMON_DISP_HAL_INFINITY6E_PUB_HAL_DISP_H_

#include "../../pub/hal_disp_st.h"

typedef struct
{
} HalDispHwContain_t;

void HalDispSetOutputWidth(short unsigned int u16Val);

void HalDispSetOutputHeight(short unsigned int u16Val);

void HalDispSetBaseAddr(long unsigned int u32YBase, long unsigned int u32CBase, short unsigned int u16FrameIdx);

void HalDispSetOutPutOnOff(unsigned char bEn);

void HalDispSetColorFormat(HalDispPixelFormat_e enPixeFmt);

void HalDipSetBaseNum(short unsigned int u16BaseNum);

void HalDispSetInterface(long unsigned int u32Interface);

long unsigned int HalDispGetInterface(void);

void HalDispSetVSyncSt(short unsigned int u16Val);

void HalDispSetVSyncEnd(short unsigned int u16Val);

void HalDispSetVfdeSt(short unsigned int u16Val);

void HalDispSetVfdeEnd(short unsigned int u16Val);

void HalDispSetVdeSt(short unsigned int u16Val);

void HalDispSetVdeEnd(short unsigned int u16Val);

void HalDispSetVtt(short unsigned int u16Val);

void HalDispSetHSyncSt(short unsigned int u16Val);

void HalDispSetHSyncEnd(short unsigned int u16Val);

void HalDispSetHfdeSt(short unsigned int u16Val);

void HalDispSetHfdeEnd(short unsigned int u16Val);

void HalDispSetHdeSt(short unsigned int u16Val);

void HalDispSetHdeEnd(short unsigned int u16Val);

void HalDispSetHtt(short unsigned int u16Val);

void HalDispResetOdclk(unsigned char bEn);

#endif
