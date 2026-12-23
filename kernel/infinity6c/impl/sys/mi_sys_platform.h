#ifndef _IMPL_SYS_MI_SYS_PLATFORM_H_
#define _IMPL_SYS_MI_SYS_PLATFORM_H_

#include "mi_common_datatype.h"

static inline MI_U16 MI_SYS_Mma_ConfigPageMode(MI_U32 u32Length, int entrySize, MI_U64 u64Size)
{
    MI_U16 u16PageMode = 0;

    if (u64Size <= 0x20000000)
        u16PageMode = 2;
    if (u64Size <= 0x10000000)
        u16PageMode = 1;
    if (entrySize > 0 && entrySize * 1024 == 128 * 1024 && u32Length < 0x20000000)
        return 2;

    if (u64Size <= 0x8000000)
        u16PageMode = 0;
    if (entrySize > 0 && entrySize * 1024 == 32 * 1024 && u32Length < 0x8000000)
        return 0;

    return u16PageMode;
}

#endif
