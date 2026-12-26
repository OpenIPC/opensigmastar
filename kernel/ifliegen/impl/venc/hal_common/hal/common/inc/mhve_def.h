#ifndef _MHVE_DEF_H_
#define _MHVE_DEF_H_

typedef struct MHVE_DEF_PerformanceStatic_s MHVE_DEF_PerformanceStatic_t;

#include "cam_os_wrapper.h"
#include "drv_types.h"

typedef unsigned char uint8;

typedef short unsigned int uint16;

typedef unsigned int uint32;

typedef long long unsigned int uint64;

typedef signed char int8;

typedef short int int16;

typedef int int32;

typedef long long int int64;

typedef void (*PROC_PRINT)(void *, const char *, ...);

struct MHVE_DEF_PerformanceStatic_s
{
    uint64 u64TotalTime[2];
    u32 u32TotalFrame[2];
    u32 u32AvTime[2];
    CamOsTimespec_t start[2];
};

typedef struct MHVE_DEF_PerformanceStatic_s MHVE_DEF_PerformanceStatic_t;

extern int g_s32VenMemAllcReleaseCnt;

extern int g_s32VenMemProbeAllcCnt;

extern uint64 g_u64Remainder;

typedef enum
{
    E_CODEC_RET_SUCCESS = 0,
    E_CODEC_RET_FAIL = 1,
    E_CODEC_RET_FAIL_2 = 2,
    E_CODEC_RET_RETRY = 3,
} E_CODEC_RET;

enum MHVE_DEF_CODEC_STATUS_e
{
    E_CODEC_STATE_NULL = -1,
    E_CODEC_STATE_IDLE = 0,
    E_CODEC_STATE_BUSY = 1,
    E_CODEC_STATE_DONE = 2,
    E_CODEC_STATE_HW_TIMEOUT = 3,
    E_CODEC_STATE_OUTBUF_FULL = 4,
    E_CODEC_STATE_BSBUF_EMPTY = 4,
    E_CODEC_STATE_RING_FULL = 5,
    E_CODEC_STATE_SLICE_DONE = 6,
    E_CODEC_STATE_DROP_FRAME = 7,
    E_CODEC_STATE_INSUFF_VLCBUF = 8,
    E_CODEC_STATE_HEADER_DONE = 9,
    E_CODEC_STATE_RE_ENCODE = 10,
    E_CODEC_STATE_BSBUF_OVERFLOW = 11,
    E_CODEC_STATE_OTHERS = 12,
};

typedef enum MHVE_DEF_CODEC_STATUS_e codec_status_e;

enum MHVE_DEF_INPUT_MODE_e
{
    E_VENC_INPUT_NORMAL = 1,
    E_VENC_INPUT_RING = 2,
    E_VENC_INPUT_IMI = 4,
};

typedef enum MHVE_DEF_INPUT_MODE_e input_mode_e;

enum MHVE_DEF_TOPRISC_STATUS_e
{
    E_TOPRISC_STATUS_IDEL = 0,
    E_TOPRISC_STATUS_BOOT_DONE = 1,
    E_TOPRISC_STATUS_DEV_READY = 2,
    E_TOPRISC_STATUS_BUSY = 3,
    E_TOPRISC_STATUS_DEINIT = 4,
    E_TOPRISC_STATUS_DEINIT_DONE = 5,
    E_TOPRISC_STATUS_SUSPEND = 6,
    E_TOPRISC_STATUS_SUSPEND_DONE = 247,
    E_TOPRISC_STATUS_MAGIC_ERR = 255,
    E_TOPRISC_STATUS_ALGTAG_ERR = 256,
};

#endif
