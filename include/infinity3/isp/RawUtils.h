#ifndef _RAWUTILS_H_
#define _RAWUTILS_H_

#include "MsTypes.h"

void RawAlignToLSBorMSB(bool, unsigned int, unsigned int, unsigned short *);
int IntpU8(u8 *, u8 *, u8 *, u32, u32, u32, u32, bool);
int IntpU32(u32 *, u32 *, u32 *, u32, u32, u32, u32, bool);
int IntpU16(u16 *, u16 *, u16 *, u32, u32, u32, u32, bool);
int RawGetBayerID(u32, char *);

#endif
