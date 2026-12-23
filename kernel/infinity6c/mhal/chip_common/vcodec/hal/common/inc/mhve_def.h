#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_COMMON_INC_MHVE_DEF_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_COMMON_INC_MHVE_DEF_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef unsigned char uchar;

typedef unsigned char uint8;

typedef short unsigned int uint16;

typedef unsigned int uint32;

typedef long long unsigned int uint64;

typedef signed char int8;

typedef short int int16;

typedef int int32;

typedef long long int int64;

typedef uint64 PhyAddr;

typedef enum
{
    VEN_LOG_TAG_MHE_DEFAULT = 0,
    VEN_LOG_TAG_MFE_DEFAULT = 1,
    VEN_LOG_TAG_SYS = 2,
    VEN_LOG_TAG_JPE_DEFAULT = 3,
    VEN_LOG_TAG_JPE_IOS = 4,
    VEN_LOG_TAG_JPE_OPS = 5,
    VEN_LOG_TAG_JPE_DEV = 6,
    VEN_LOG_TAG_JPE_CTX = 7,
    VEN_LOG_TAG_JPE_ENC = 8,
    VEN_LOG_TAG_WRAPPER = 9,
    VEN_LOG_TAG_DEBUG = 10,
    VEN_LOG_TAG_VPUAPI = 11,
    VEN_LOG_TAG_VPUFUN = 12,
    VEN_LOG_TAG_WAVE5 = 13,
    VEN_LOG_TAG_PRODUCT = 14,
    VEN_LOG_TAG_VDI = 15,
    VEN_LOG_TAG_OPS = 16,
    VCODEC_LOG_TAG_UT = 17,
    VCODEC_LOG_TAG_DEFAULT = 18,
    VDE_LOG_TAG_MHAL_DEFAULT = 19,
    VEN_LOG_TAG_MAX_NUM = 20,
} ven_tag_e;

struct _ven_tag_entry_
{
    ven_tag_e tagIdx;
    char *tagStr;
    int logLevel;
};

typedef struct _ven_tag_entry_ ven_tag_entry;

typedef struct
{
    uint64 u64TotalTime[2];
    u32 u32TotalFrame[2];
    u32 u32AvTime[2];
    CamOsTimespec_t start[2];
} ST_PerformanceStatic;

extern ven_tag_entry g_stVenLogFilters[20];

extern int g_s32VenMemAllcReleaseCnt;

extern uint64 g_u64Remainder;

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
    CODEC_STATE_OTHERS = 10,
};

typedef enum CODEC_STATUS_e codec_status_e;

enum INPUT_MODE_e
{
    VENC_INPUT_NORMAL = 1,
    VENC_INPUT_HANDSHAKE = 2,
    VENC_INPUT_RING = 4,
    VENC_INPUT_IMI = 8,
    VENC_INPUT_EMI = 16,
};

typedef enum INPUT_MODE_e input_mode_e;

#endif
