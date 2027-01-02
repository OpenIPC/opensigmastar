#include "opr_rw.h"

extern unsigned int phyAddr;

#define BANK_MIN 0x2
#define BANK_MAX 0x153f

int IspSetReg(u32 bank, u32 offset, u32 value)
{
	u32 *ptr;

	if (bank < BANK_MIN || bank > BANK_MAX)
		return -1;
	ptr = (u32 *)(phyAddr + bank * 0x200) + offset;
	*ptr = value;
	return 0;
}

int IspGetReg(u32 bank, u32 offset, u32 *value)
{
	u32 *ptr;

	if (bank < BANK_MIN || bank > BANK_MAX)
		return -1;
	ptr = (u32 *)(phyAddr + bank * 0x200) + offset;
	*value = *ptr;
	return 0;
}

u32 *OprGetBase(u32 bank, u32 offset)
{
	return (u32 *)(phyAddr + bank * 0x200) + offset;
}
