#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_PUB_MHAL_VCODEC_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_PUB_MHAL_VCODEC_H_

#include "../../../../include/common/mhal_common.h"

typedef VOID *MHAL_VCODEC_INST_HANDLE;

typedef enum
{
    E_MHAL_VCODEC_FRM_DONE = 0,
    E_MHAL_VCODEC_BUF_RDY_UNDER_RUN = 1,
    E_MHAL_VCODEC_BUF_RDY = 2,
    E_MHAL_VCODEC_SLICE_DONE = 3,
    E_MHAL_VCODEC_RING_FULL = 4,
    E_MHAL_VCODEC_OTHERS = 5,
    E_MHAL_VCODEC_RING_DROP = 6,
    E_MHAL_VCODEC_RE_ENCODE = 7,
    E_MHAL_VCODEC_HW_TIMEOUT = 8,
    E_MHAL_VCODEC_INIT_SEQ = 9,
    E_MHAL_VCODEC_INSUFF_VLC = 10,
    E_MHAL_VCODEC_IRQ_STATUS_MAX = 11,
} MHAL_VCODEC_IrqStatus_e;

typedef enum
{
    E_MHAL_VCODEC_TASK_NORMAL = 0,
    E_MHAL_VCODEC_TASK_TIMEOUT = 1,
    E_MHAL_VCODEC_TASK_RESET = 2,
    E_MHAL_VCODEC_DEV_HANG = 3,
    E_MHAL_VCODEC_DEV_PRE_RESET_SUCCEED = 4,
    E_MHAL_VCODEC_DEV_RESET_SUCCEED = 5,
} MHAL_VCODEC_ResetStatus_e;

typedef enum
{
    E_MHAL_VCODEC_FMT_NV12 = 0,
    E_MHAL_VCODEC_FMT_NV21 = 1,
    E_MHAL_VCODEC_FMT_YUYV = 2,
    E_MHAL_VCODEC_FMT_YVYU = 3,
} MHAL_VCODEC_Fmt_e;

struct MHAL_VCODEC_Version_s
{
    MS_U32 u32Size;
    union
    {
        struct
        {
            MS_U8 u8VersionMajor;
            MS_U8 u8VersionMinor;
            MS_U8 u8Revision;
            MS_U8 u8Step;
        } s;
        MS_U32 u32Version;
    };
};

typedef struct MHAL_VCODEC_Version_s MHAL_VCODEC_Version_t;

struct MHAL_VCODEC_Resoluton_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_U32 u32Width;
    MS_U32 u32Height;
    MHAL_VCODEC_Fmt_e eFmt;
};

typedef struct MHAL_VCODEC_Resoluton_s MHAL_VCODEC_Resoluton_t;

struct MHAL_VCODEC_Status_s
{
    MHAL_VCODEC_IrqStatus_e eIrqSts;
    MS_U64 phyCurrInBuf;
    MS_U64 phyCurrOutBuf;
    MS_U32 u32CurrOutBufSize;
    MHAL_VCODEC_Resoluton_t stResolution;
    MHAL_VCODEC_INST_HANDLE phInst;
};

typedef struct MHAL_VCODEC_Status_s MHAL_VCODEC_Status_t;

struct MHAL_VCODEC_Reset_Status_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VCODEC_ResetStatus_e eResetSts;
    MHAL_VCODEC_INST_HANDLE phInst;
};

typedef struct MHAL_VCODEC_Reset_Status_s MHAL_VCODEC_Reset_Status_t;

#endif
