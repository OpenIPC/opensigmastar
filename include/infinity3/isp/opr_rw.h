#ifndef _OPR_RW_H_
#define _OPR_RW_H_

#include "MsTypes.h"

int IspSetReg(u32 bank, u32 offset, u32 value);
int IspGetReg(u32 bank, u32 offset, u32 *value);
u32 *OprGetBase(u32 bank, u32 offset);

#endif
