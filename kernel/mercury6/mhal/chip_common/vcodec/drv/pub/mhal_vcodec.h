#ifndef _CHIP_COMMON_VCODEC_DRV_PUB_MHAL_VCODEC_H_
#define _CHIP_COMMON_VCODEC_DRV_PUB_MHAL_VCODEC_H_

#include "../../../../include/common/mhal_common.h"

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
} MHAL_VCODEC_IrqStatus_e;

typedef enum
{
    E_MHAL_VCODEC_TASK_IDLE = 0,
    E_MHAL_VCODEC_TASK_BUSY = 1,
    E_MHAL_VCODEC_TASK_DONE = 2,
    E_MHAL_VCODEC_TASK_HW_TIMEOUT = 3,
    E_MHAL_VCODEC_TASK_DROP = 4,
} MHAL_VCODEC_InstanceStatus_e;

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
    E_MHAL_VCODEC_IMI_MODE_STATIC = 0,
    E_MHAL_VCODEC_IMI_MODE_DYNAMIC = 1,
    E_MHAL_VCODEC_IMI_MODE_OFF = 2,
    E_MHAL_VCODEC_IMI_MAX = 3,
} MHAL_VCODEC_ImiMode_e;

typedef enum
{
    E_MHAL_VCODEC_RESET_FAIL = 0,
    E_MHAL_VCODEC_RESET_SUCCEED = 1,
    E_MHAL_VCODEC_RESET_WAIT_CB = 2,
} MHAL_VCODEC_ResetResult_e;

typedef enum
{
    E_MHAL_VCODEC_PRE_RESET_FAIL = 0,
    E_MHAL_VCODEC_PRE_RESET_SUCCEED = 1,
    E_MHAL_VCODEC_PRE_RESET_WAIT_CB = 2,
} MHAL_VCODEC_PreResetResult_e;

typedef VOID *MHAL_VCODEC_DEV_HANDLE;

typedef VOID *MHAL_VCODEC_INST_HANDLE;

typedef void MHAL_VCODEC_Param_t;

struct MHAL_VCODEC_PARAM_Int_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_U32 u32Val;
};

typedef struct MHAL_VCODEC_PARAM_Int_s MHAL_VCODEC_ParamInt_t;

struct MHAL_VCODEC_Buffer_s
{
    MS_U64 u64phyAddress;
    void *pVirtualAddress;
    MS_U32 u32Size;
    MS_U32 u32Srtide;
};

typedef struct MHAL_VCODEC_Buffer_s MHAL_VCODEC_Buffer_t;

struct MHAL_VCODEC_ImiInfo_s
{
    MHAL_VCODEC_Buffer_t stImiBuffer;
    MHAL_VCODEC_ImiMode_e eImiMode;
};

typedef struct MHAL_VCODEC_ImiInfo_s MHAL_VCODEC_ImiInfo_t;

struct MHAL_VCODEC_Rect_s
{
    MS_U32 u32X;
    MS_U32 u32Y;
    MS_U32 u32W;
    MS_U32 u32H;
};

typedef struct MHAL_VCODEC_Rect_s MHAL_VCODEC_Rect_t;

struct MHAL_VCODEC_Status_s
{
    MHAL_VCODEC_IrqStatus_e eIrqSts;
    MS_U64 phyCurrInBuf;
    MS_U64 phyCurrOutBuf;
    MS_U32 u32CurrOutBufSize;
    MHAL_VCODEC_INST_HANDLE phInst;
};

typedef struct MHAL_VCODEC_Status_s MHAL_VCODEC_Status_t;

struct MHAL_VCODEC_ISR_CB_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    void (*IsrCB)(int, void *);
};

typedef struct MHAL_VCODEC_ISR_CB_s MHAL_VCODEC_ISR_CB_t;

struct MHAL_VCODEC_Reset_Status_s
{
    MHAL_VCODEC_ResetStatus_e eResetSts;
    MHAL_VCODEC_INST_HANDLE phInst;
};

typedef struct MHAL_VCODEC_Reset_Status_s MHAL_VCODEC_Reset_Status_t;

struct MHAL_VCODEC_RESET_CB_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    void (*ResetCB)(int, void *);
};

typedef struct MHAL_VCODEC_RESET_CB_s MHAL_VCODEC_RESET_CB_t;

struct MHAL_VCODEC_DevSupport_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_BOOL bDevSupport;
};

typedef struct MHAL_VCODEC_DevSupport_s MHAL_VCODEC_DevSupport_t;

struct MHAL_VCODEC_DevReset_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VCODEC_ResetResult_e eResetResult;
};

typedef struct MHAL_VCODEC_DevReset_s MHAL_VCODEC_DevReset_t;

struct MHAL_VCODEC_DevPreReset_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VCODEC_PreResetResult_e ePreResetResult;
};

typedef struct MHAL_VCODEC_DevPreReset_s MHAL_VCODEC_DevPreReset_t;

struct MHAL_VCODEC_MMA_CB_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_S32 (*AllocMma)(MHAL_VCODEC_INST_HANDLE, MS_U8 *, MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*FreeMma)(MHAL_VCODEC_INST_HANDLE, MS_PHYADDR);
    void *(*Map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*Unmap)(void *);
    MS_S32 (*Flush)(void *, MS_U32);
    MS_S32 (*GetMMaHeapName)(MS_U8 *, MS_U32, MS_U32, MS_U32);
    MS_S32 (*SetMiuProtectMMa)(MS_U8 *, MS_U32 *, MS_U32, MS_BOOL);
};

typedef struct MHAL_VCODEC_MMA_CB_s MHAL_VCODEC_MMA_CB_t;

#endif
