#ifndef _IMPL_VENC_HAL_COMMON_HAL_COMMON_INC_MHVE_DEF_H_
#define _IMPL_VENC_HAL_COMMON_HAL_COMMON_INC_MHVE_DEF_H_

#include "cam_os_wrapper.h"
#include "ms_platform.h"

typedef unsigned char uchar;

typedef short unsigned int ushort;

typedef unsigned int uint;

typedef unsigned char uint8;

typedef short unsigned int uint16;

typedef unsigned int uint32;

typedef long long unsigned int uint64;

typedef signed char int8;

typedef short int int16;

typedef int int32;

typedef long long int int64;

typedef void (*PROC_PRINT)(void *, const char *, ...);

typedef struct
{
    uint64 u64TotalTime[2];
    u32 u32TotalFrame[2];
    u32 u32AvTime[2];
    CamOsTimespec_t start[2];
} ST_PerformanceStatic;

extern int g_s32VenMemAllcReleaseCnt;

extern int g_s32VenMemProbeAllcCnt;

extern uint64 g_u64Remainder;

#define VEN_MEM_ALLOC(ptr, size, line)                                       \
    do                                                                       \
    {                                                                        \
        (ptr) = CamOsMemCalloc(1, (size));                                   \
        if ((ptr) == NULL)                                                   \
        {                                                                    \
            CamOsPrintf("[%s:%u] MemAlloc ERR\n", __FUNCTION__, (line));     \
        }                                                                    \
        else                                                                 \
        {                                                                    \
            g_s32VenMemAllcReleaseCnt++;                                     \
            CamOsMemset((ptr), 0, (size));                                   \
        }                                                                    \
    } while (0)

#define VEN_MEM_FREE(ptr, line)                                              \
    do                                                                       \
    {                                                                        \
        if ((ptr) != NULL)                                                   \
        {                                                                    \
            CamOsMemRelease(ptr);                                            \
            (ptr) = NULL;                                                    \
            g_s32VenMemAllcReleaseCnt--;                                     \
        }                                                                    \
        else                                                                 \
        {                                                                    \
            CamOsPrintf("[%s:%u] MemFree ERR\n", __FUNCTION__, (line));      \
        }                                                                    \
    } while (0)

typedef enum
{
    E_CODEC_RET_SUCCESS = 0,
    E_CODEC_RET_FAIL = 1,
} E_CODEC_RET;

enum CODEC_STATUS_e
{
    CODEC_STATE_NULL = -1,
    CODEC_STATE_IDLE = 0,
    CODEC_STATE_BUSY = 1,
    CODEC_STATE_DONE = 2,
    CODEC_STATE_HW_TIMEOUT = 3,
    CODEC_STATE_OUTBUF_FULL = 4,
    CODEC_STATE_BSBUF_EMPTY = 4,
    CODEC_STATE_RING_FULL = 5,
    CODEC_STATE_SLICE_DONE = 6,
    CODEC_STATE_DROP_FRAME = 7,
    CODEC_STATE_INSUFF_VLCBUF = 8,
    CODEC_STATE_HEADER_DONE = 9,
    CODEC_STATE_RE_ENCODE = 10,
    CODEC_STATE_OTHERS = 11,
};

typedef enum CODEC_STATUS_e codec_status_e;

enum INPUT_MODE_e
{
    VENC_INPUT_NORMAL = 1,
    VENC_INPUT_RING = 2,
    VENC_INPUT_IMI = 4,
};

typedef enum INPUT_MODE_e input_mode_e;

static inline void _HalVencOpsVencCmdWrite(void *base, int offset, short unsigned int value, u64 *buf, uint32 *pCount)
{
    uint32 uVar1;

    uVar1 = *pCount;
    *pCount = uVar1 + 1;
    *(u32 *)(buf + uVar1) = ((u32)((int)base + offset * 4) & 0xffffff) >> 1;
    *(u32 *)((int)buf + uVar1 * 8 + 4) = ~(~((u32)value << 0x10) >> 0x10);
}

#endif
