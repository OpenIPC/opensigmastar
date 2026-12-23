#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_COMMON_INC_HAL_VCODEC_COMMON_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_COMMON_INC_HAL_VCODEC_COMMON_H_

#include "mhve_def.h"
#include <linux/types.h>

enum E_VCODEC_TYPE_e
{
    E_VCODEC_TYPE_NONE = 0,
    E_VCODEC_TYPE_ENC_AVC = 1,
    E_VCODEC_TYPE_ENC_HEVC = 2,
    E_VCODEC_TYPE_ENC = 3,
    E_VCODEC_TYPE_DEC_AVC = 16,
    E_VCODEC_TYPE_DEC_HEVC = 32,
    E_VCODEC_TYPE_DEC = 48,
    E_VCODEC_TYPE_ENC_JPEG = 256,
};

typedef enum E_VCODEC_TYPE_e E_VCODEC_TYPE;

typedef struct
{
    u64 u64phyAddress;
    void *pVirtualAddress;
    u32 u32Size;
    u32 u32Stride;
} ST_VcodecBuffer;

typedef struct
{
    int32 (*Alloc)(void *, uchar *, uchar *, uint32, uint64 *);
    int32 (*Free)(void *, uint64);
    void *(*Map)(uint64, uint32, uchar);
    void (*Unmap)(void *);
    int32 (*Flush)(void *, uint32);
    int32 (*GetMMaHeapName)(uchar *, uint32, uint32, uint32);
    int32 (*SetMiuProtectMMa)(uchar *, uint32 *, uint32, uchar);
} EncMMACB;

#endif
