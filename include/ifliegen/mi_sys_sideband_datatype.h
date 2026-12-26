#ifndef _MI_SYS_SIDEBAND_DATATYPE_H_
#define _MI_SYS_SIDEBAND_DATATYPE_H_

#include "mi_common.h"

#define MI_SYS_SIDEBAND_DATA_FRAMEID 0x00000001
#define MI_SYS_SIDEBAND_DATA_AEINFO 0x00000002
#define MI_SYS_SIDEBAND_DATA_FRAMESTARTPTS 0x00000003

typedef struct MI_SYS_SidebandData_AeInfo_s
{
    MI_U8 u8SnrId;
    MI_U32 u32IspGain;
    MI_U32 u32SnrGain;
    MI_U32 u32Shutter;
} MI_SYS_SidebandData_AeInfo_t;

#endif
