#ifndef _I2M_MHVE_DEF_H_
#define _I2M_MHVE_DEF_H_

#include "cam_os_wrapper.h"

typedef unsigned int uint32;

typedef long long unsigned int uint64;

typedef int int32;

typedef long long int int64;

typedef enum
{
    VEN_LOG_TAG_MHE_DEFAULT = 0,
    VEN_LOG_TAG_MHE_IOS = 1,
    VEN_LOG_TAG_MHE_OPS = 2,
    VEN_LOG_TAG_MHE_CTX = 3,
    VEN_LOG_TAG_MHE_RQC = 4,
    VEN_LOG_TAG_MHE_PMBR = 5,
    VEN_LOG_TAG_MHE_HAL = 6,
    VEN_LOG_TAG_MHE_ENC = 7,
    VEN_LOG_TAG_MFE_DEFAULT = 8,
    VEN_LOG_TAG_MFE_IOS = 9,
    VEN_LOG_TAG_MFE_OPS = 10,
    VEN_LOG_TAG_MFE_CTX = 11,
    VEN_LOG_TAG_MFE_RQC = 12,
    VEN_LOG_TAG_MFE_PMBR = 13,
    VEN_LOG_TAG_MFE_HAL = 14,
    VEN_LOG_TAG_MFE_ENC = 15,
    VEN_LOG_TAG_SYS = 16,
    VEN_LOG_TAG_JPE = 17,
    VEN_LOG_TAG_MAX_NUM = 18,
} ven_tag_e;

struct _ven_tag_entry_
{
    ven_tag_e tag_idx;
    char *tag_str;
    int log_level;
};

typedef struct _ven_tag_entry_ ven_tag_entry;

extern ven_tag_entry ven_log_filters[18];

extern int ven_reg_log_on;

extern int ven_mem_allc_release_cnt;

extern uint64 g_uiremainder;

enum _codec_status_e
{
    CODEC_STATE_NULL = -1,
    CODEC_STATE_IDLE = 0,
    CODEC_STATE_BUSY = 1,
    CODEC_STATE_DONE = 2,
    CODEC_STATE_HW_TIMEOUT = 3,
    CODEC_STATE_OUTBUF_FULL = 4,
    CODEC_STATE_RING_FULL = 5,
    CODEC_STATE_OTHERS = 6,
};

typedef enum _codec_status_e codec_status_e;

enum _input_mode_e
{
    VENC_INPUT_NORMAL = 0,
    VENC_INPUT_HANDSHAKE = 1,
    VENC_INPUT_RING = 2,
    VENC_INPUT_IMI = 3,
    VENC_INPUT_EMI = 4,
};

typedef enum _input_mode_e input_mode_e;

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 1)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define MEM_ALLC(s)                 \
    ({                              \
        ven_mem_allc_release_cnt++; \
        CamOsMemAlloc(s);           \
    })

#define MEM_CALLC(n, s)             \
    ({                              \
        ven_mem_allc_release_cnt++; \
        CamOsMemCalloc(n, s);       \
    })

#define MEM_FREE(p)                 \
    do                              \
    {                               \
        CamOsMemRelease(p);         \
        ven_mem_allc_release_cnt--; \
    } while (0)

#endif
