#ifndef _MHAL_VENC_H_
#define _MHAL_VENC_H_

#include "../../../../include/common/mhal_common.h"

typedef void MHAL_VENC_Param_t;

typedef VOID *MHAL_VENC_DEV_HANDLE;

typedef VOID *MHAL_VENC_INST_HANDLE;

typedef MS_U32 MHAL_VENC_IDX;

typedef enum
{
    E_MHAL_VENC_MOD_TYPE_264E = 0,
    E_MHAL_VENC_MOD_TYPE_265E = 1,
    E_MHAL_VENC_MOD_TYPE_JPEG = 2,
    E_MHAL_VENC_MOD_TYPE_MAX = 3,
} MHAL_VENC_ModeType_e;

typedef enum
{
    E_MHAL_VENC_IDX = 0x80030000,
    E_MHAL_VENC_HW_IRQ_NUM = 0x80030001,
    E_MHAL_VENC_HW_CMDQ_BUF_LEN = 0x80030002,
    E_MHAL_VENC_HW_RESOLUTION_ALIGN = 0x80030003,
    E_MHAL_VENC_IDX_STREAM_ON = 0x80030004,
    E_MHAL_VENC_IDX_STREAM_OFF = 0x80030005,
    E_MHAL_VENC_PARTIAL_NOTIFY = 0x80030006,
    E_MHAL_VENC_ENABLE_IDR = 0x80030007,
    E_MAHL_VENC_CROP = 0x80030008,
    E_MHAL_VENC_ROI = 0x80030009,
    E_MHAL_VENC_USER_DATA = 0x8003000a,
    E_MHAL_VENC_RESTORE = 0x8003000b,
    E_MHAL_VENC_FRAME_CFG = 0x8003000c,
    E_MHAL_VENC_FLUSH_FUNC = 0x8003000d,
    E_MHAL_VENC_HW_RESOLUTION_SPEC = 0x8003000e,
    E_MHAL_VENC_REC_REF_RING_ENABLE = 0x8003000f,
    E_MHAL_VENC_INTRA_REFRESH = 0x80030010,
    E_MHAL_VENC_INFO_DUMP = 0x80030011,
    E_MHAL_VENC_CUSTOMER_CMD = 0x80030012,
    E_MHAL_VENC_CLK = 0x80030013,
    E_MHAL_VENC_MMA_CB = 0x80030014,
    E_MHAL_VENC_INPUT_MODE = 0x80030015,
    E_MHAL_VENC_MAX_ENCODE_RESOLUTION = 0x80030016,
    E_MHAL_VENC_CLK_2NDPU = 0x80030017,
    E_MHAL_VENC_CUSTOMER_MAP_BUF = 0x80030018,
    E_MHAL_VENC_SET_FW_PATH = 0x80030019,
    E_MHAL_VENC_EXTRA_CAPABILITY = 0x8003001a,
    E_MHAL_VENC_MD_INFO = 0x8003001b,
    E_MHAL_VENC_ISR_CB = 0x8003001c,
    E_MHAL_VENC_HW_RESET = 0x8003001d,
    E_MHAL_VENC_DEV_SW_SPEC = 0x8003001e,
    E_MHAL_VENC_DEV_HW_PRERESET = 0x8003001f,
    E_MHAL_VENC_CLK_AXI = 0x80030020,
    E_MHAL_VENC_RESET_CB = 0x80030021,
    E_MHAL_VENC_NEXT_FRAME_ATTR = 0x80030022,
    E_MHAL_VENC_DEV_MAX_SRAM_SIZE = 0x80030023,
    E_MHAL_VENC_DEV_SUPPORT = 0x80030024,
    E_MHAL_VENC_SAD_CFG = 0x80030025,
    E_MHAL_VENC_REALTIME_FPS = 0x80030026,
    E_MHAL_VENC_DEV_BASE_ADDR = 0x80030027,
    E_MHAL_VENC_INPUT_COMPRESS = 0x80030028,
    E_MHAL_VENC_BIND_INSTANCE = 0x80030029,
    E_MHAL_VENC_IDX_MAX = 0x8003002a,
    E_MHAL_VENC_JPEG_IDX = 0x80020000,
    E_MHAL_VENC_JPEG_RESOLUTION = 0x80020001,
    E_MHAL_VENC_JPEG_CROP = 0x80020002,
    E_MHAL_VENC_JPEG_RC = 0x80020003,
    E_MHAL_VENC_JPEG_RESTART_INTERVAL = 0x80020004,
    E_MHAL_VENC_JPEG_HEADER_REMOVE = 0x80020005,
    E_MHAL_VENC_JPEG_USER_DATA = 0x80020006,
    E_MHAL_VENC_JPEG_IDX_MAX = 0x80020007,
    E_MHAL_VENC_264_RESOLUTION = 0x80000000,
    E_MHAL_VENC_264_CROP = 0x80000001,
    E_MHAL_VENC_264_REF = 0x80000002,
    E_MHAL_VENC_264_VUI = 0x80000003,
    E_MHAL_VENC_264_DBLK = 0x80000004,
    E_MHAL_VENC_264_ENTROPY = 0x80000005,
    E_MHAL_VENC_264_TRANS = 0x80000006,
    E_MHAL_VENC_264_INTRA_PRED = 0x80000007,
    E_MHAL_VENC_264_INTER_PRED = 0x80000008,
    E_MHAL_VENC_264_I_SPLIT_CTL = 0x80000009,
    E_MHAL_VENC_264_PROFILE = 0x8000000a,
    E_MHAL_VENC_264_ROI = 0x8000000b,
    E_MHAL_VENC_264_RC = 0x8000000c,
    E_MHAL_VENC_264_RC_ADVANCE = 0x8000000d,
    E_MHAL_VENC_264_USER_DATA = 0x8000000e,
    E_MHAL_VENC_264_SEI = 0x8000000f,
    E_MHAL_VENC_264_IDX_MAX = 0x80000010,
    E_MHAL_VENC_265_RESOLUTION = 0x80010000,
    E_MHAL_VENC_265_CROP = 0x80010001,
    E_MHAL_VENC_265_REF = 0x80010002,
    E_MHAL_VENC_265_VUI = 0x80010003,
    E_MHAL_VENC_265_DBLK = 0x80010004,
    E_MHAL_VENC_265_TRANS = 0x80010005,
    E_MHAL_VENC_265_INTRA_PRED = 0x80010006,
    E_MHAL_VENC_265_INTER_PRED = 0x80010007,
    E_MHAL_VENC_265_I_SPLIT_CTL = 0x80010008,
    E_MHAL_VENC_265_ROI = 0x80010009,
    E_MHAL_VENC_265_RC = 0x8001000a,
    E_MHAL_VENC_265_RC_ADVANCE = 0x8001000b,
    E_MHAL_VENC_265_USER_DATA = 0x8001000c,
    E_MHAL_VENC_265_EARLY_TERMINATE = 0x8001000d,
    E_MHAL_VENC_265_SEI = 0x8001000e,
    E_MHAL_VENC_265_IDX_MAX = 0x8001000f,
} MHAL_VENC_Idx_e;

typedef enum
{
    E_MHAL_VENC_RC_MODE_H264CBR = 1,
    E_MHAL_VENC_RC_MODE_H264VBR = 2,
    E_MHAL_VENC_RC_MODE_H264AVBR = 3,
    E_MHAL_VENC_RC_MODE_H264UBR = 4,
    E_MHAL_VENC_RC_MODE_H264FIXQP = 5,
    E_MHAL_VENC_RC_MODE_H265CBR = 6,
    E_MHAL_VENC_RC_MODE_H265VBR = 7,
    E_MHAL_VENC_RC_MODE_H265AVBR = 8,
    E_MHAL_VENC_RC_MODE_H265UBR = 9,
    E_MHAL_VENC_RC_MODE_H265FIXQP = 10,
    E_MHAL_VENC_RC_MODE_JPEGFIXQP = 11,
    E_MHAL_VENC_RC_MODE_JPEGCBR = 12,
    E_MHAL_VENC_RC_MODE_JPEGVBR = 13,
    E_MHAL_VENC_RC_MODE_MAX = 14,
} MHAL_VENC_RCMode_e;

typedef enum
{
    E_MHAL_VENC_RC_PARAM_H264CBR = 1,
    E_MHAL_VENC_RC_PARAM_H264VBR = 2,
    E_MHAL_VENC_RC_PARAM_H264AVBR = 3,
    E_MHAL_VENC_RC_PARAM_H265CBR = 4,
    E_MHAL_VENC_RC_PARAM_H265VBR = 5,
    E_MHAL_VENC_RC_PARAM_H265AVBR = 6,
    E_MHAL_VENC_RC_PARAM_MAX = 7,
} MHAL_VENC_ParamRCMode_e;

typedef enum
{
    E_MHAL_VENC_FRM_DONE = 0,
    E_MHAL_VENC_BUF_RDY_UNDER_RUN = 1,
    E_MHAL_VENC_BUF_RDY = 2,
    E_MHAL_VENC_SLICE_DONE = 3,
    E_MHAL_VENC_RING_FULL = 4,
    E_MHAL_VENC_OTHERS = 5,
    E_MHAL_VENC_RING_DROP = 6,
    E_MHAL_VENC_RE_ENCODE = 7,
    E_MHAL_VENC_HW_TIMEOUT = 8,
    E_MHAL_VENC_INIT_SEQ = 9,
    E_MHAL_VENC_INSUFF_VLC = 10,
    E_MHAL_VENC_IRQ_STATUS_MAX = 11,
} MHAL_VENC_IrqStatus_e;

typedef enum
{
    E_MHAL_VENC_TASK_IDLE = 0,
    E_MHAL_VENC_TASK_BUSY = 1,
    E_MHAL_VENC_TASK_DONE = 2,
    E_MHAL_VENC_TASK_HW_TIMEOUT = 3,
    E_MHAL_VENC_TASK_DROP = 4,
} MHAL_VENC_InstanceStatus_e;

typedef enum
{
    E_MHAL_VENC_TASK_NORMAL = 0,
    E_MHAL_VENC_TASK_TIMEOUT = 1,
    E_MHAL_VENC_TASK_RESET = 2,
    E_MHAL_VENC_DEV_HANG = 3,
    E_MHAL_VENC_DEV_PRE_RESET_SUCCEED = 4,
    E_MHAL_VENC_DEV_RESET_SUCCEED = 5,
} MHAL_VENC_ResetStatus_e;

typedef enum
{
    E_MHAL_VENC_IMI_MODE_STATIC = 0,
    E_MHAL_VENC_IMI_MODE_DYNAMIC = 1,
    E_MHAL_VENC_IMI_MODE_OFF = 2,
    E_MHAL_VENC_IMI_MAX = 3,
} MHAL_VENC_ImiMode_e;

typedef enum
{
    E_MHAL_VENC_RESET_FAIL = 0,
    E_MHAL_VENC_RESET_SUCCEED = 1,
    E_MHAL_VENC_RESET_WAIT_CB = 2,
} MHAL_VENC_ResetResult_e;

typedef enum
{
    E_MHAL_VENC_PRE_RESET_FAIL = 0,
    E_MHAL_VENC_PRE_RESET_SUCCEED = 1,
    E_MHAL_VENC_PRE_RESET_WAIT_CB = 2,
} MHAL_VENC_PreResetResult_e;

typedef enum
{
    E_MHAL_VENC_FMT_NV12 = 0,
    E_MHAL_VENC_FMT_NV21 = 1,
    E_MHAL_VENC_FMT_YUYV = 2,
    E_MHAL_VENC_FMT_YVYU = 3,
} MHAL_VENC_InputFmt_e;

typedef enum
{
    E_MHAL_VENC_ROI_MODE_ROIAREA = 0,
    E_MHAL_VENC_ROI_MODE_QPMAP = 1,
    E_MHAL_VENC_ROI_MODE_BGFPS = 2,
    E_MHAL_VENC_ROI_MODE_SMARTVC = 3,
} MHAL_VENC_RoiMode_e;

typedef enum
{
    E_MHAL_VENC_INPUT_NORMAL = 0,
    E_MHAL_VENC_INPUT_HANDSHAKE = 1,
    E_MHAL_VENC_INPUT_RING = 2,
    E_MHAL_VENC_INPUT_IMI = 3,
    E_MHAL_VENC_INPUT_EMI = 4,
} MHAL_VENC_InputMode_e;

typedef enum
{
    E_MHAL_VENC_RING_BUFFER_ONE = 0,
    E_MHAL_VENC_RING_BUFFER_HALF = 1,
    E_MHAL_VENC_RING_BUFFER_WITHIN_ONE_ANY = 2,
    E_MHAL_VENC_RING_BUFFER_AUTO = 3,
    E_MHAL_VENC_RING_BUFFER_UDMA = 4,
} MHAL_VENC_RingBufferMode_e;

typedef enum
{
    E_MHAL_VENC_264_PROFILE_BP = 66,
    E_MHAL_VENC_264_PROFILE_MP = 77,
    E_MHAL_VENC_264_PROFILE_HP = 100,
} MHAL_VENC_264_Profile_e;

typedef enum
{
    E_MHAL_VENC_CUSTOMER_HEADER_FORCE_16 = 0,
    E_MHAL_VENC_CUSTOMER_MAX = 1,
} MHAL_VENC_Customer_CMD_e;

typedef enum
{
    E_MHAL_VENC_SCALE_DOWN_1 = 0,
    E_MHAL_VENC_SCALE_DOWN_2 = 1,
    E_MHAL_VENC_SCALE_DOWN_4 = 2,
    E_MHAL_VENC_SCALE_DOWN_8 = 3,
    E_MHAL_VENC_SCALE_DOWN_MAX = 4,
} MHAL_VENC_Scale_Down_Ratio_e;

typedef enum
{
    E_MHAL_VENC_HEAP_FW = 0,
} MHAL_VENC_HEAP_TYPE_e;

typedef enum
{
    E_MHAL_VENC_GOP_FMT_DEFAULT = 0,
    E_MHAL_VENC_GOP_FMT_FORCE_422 = 1,
} MHAL_VENC_GOP_FMT_e;

struct MHAL_VENC_Version_s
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

typedef struct MHAL_VENC_Version_s MHAL_VENC_Version_t;

struct MHAL_VENC_Enable_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
};

typedef struct MHAL_VENC_Enable_s MHAL_VENC_Enable_t;

struct MHAL_VENC_CompressMode_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHalPixelCompressMode_e eCompressMode;
};

typedef struct MHAL_VENC_CompressMode_s MHAL_VENC_CompressMode_t;

struct MHAL_VENC_BindChnInfo_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bBind;
    MHAL_VENC_INST_HANDLE phNextInst;
};

typedef struct MHAL_VENC_BindChnInfo_s MHAL_VENC_BindChnInfo_t;

struct MHAL_VENC_PARAM_Int_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32Val;
};

typedef struct MHAL_VENC_PARAM_Int_s MHAL_VENC_ParamInt_t;

struct MHAL_VENC_EXTRA_CAPABILITY_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bExternalRingSupport;
    MS_BOOL bNeedPadding;
    MS_BOOL bImiSupport;
    MS_U32 u32ImiMaxWidth420;
    MS_U32 u32ImiMaxWidth422;
    MS_U8 u8MaxCountPerChn;
    MS_U8 u8MaxCountPerDev;
    MS_U8 u8MaxChannelNumPerDev;
    MS_BOOL bParallelChannelInqueue;
    MS_U32 u32MaxDeviceNum;
    MS_BOOL bInputCompressSupport;
    MS_BOOL bGopSupport;
    MHAL_VENC_GOP_FMT_e eGopFmt;
    MS_BOOL bBspRingSupport;
};

typedef struct MHAL_VENC_EXTRA_CAPABILITY_s MHAL_VENC_EXTRA_CAPABILITY_t;

struct MHAL_VENC_Buffer_s
{
    MS_U64 u64phyAddress;
    void *pVirtualAddress;
    MS_U32 u32Size;
    MS_U32 u32Srtide;
};

typedef struct MHAL_VENC_Buffer_s MHAL_VENC_Buffer_t;

struct MHAL_VENC_ImiInfo_s
{
    MHAL_VENC_Buffer_t stImiBuffer;
    MHAL_VENC_ImiMode_e eImiMode;
};

typedef struct MHAL_VENC_ImiInfo_s MHAL_VENC_ImiInfo_t;

struct MHAL_VENC_Rect_s
{
    MS_U32 u32X;
    MS_U32 u32Y;
    MS_U32 u32W;
    MS_U32 u32H;
};

typedef struct MHAL_VENC_Rect_s MHAL_VENC_Rect_t;

struct MHAL_VENC_Resoluton_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32Width;
    MS_U32 u32Height;
    MHAL_VENC_InputFmt_e eFmt;
};

typedef struct MHAL_VENC_Resoluton_s MHAL_VENC_Resoluton_t;

struct MHAL_VENC_Status_s
{
    MHAL_VENC_IrqStatus_e eIrqSts;
    MS_U64 phyCurrInBuf;
    MS_U64 phyCurrOutBuf;
    MS_U32 u32CurrOutBufSize;
    MHAL_VENC_Resoluton_t stResolution;
    MHAL_VENC_INST_HANDLE phInst;
};

typedef struct MHAL_VENC_Status_s MHAL_VENC_Status_t;

struct MHAL_VENC_ISR_CB_s
{
    MHAL_VENC_Version_t stVerCtl;
    void (*IsrCB)(int, void *);
};

typedef struct MHAL_VENC_ISR_CB_s MHAL_VENC_ISR_CB_t;

struct MHAL_VENC_Reset_Status_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_ResetStatus_e eResetSts;
    MHAL_VENC_INST_HANDLE phInst;
};

typedef struct MHAL_VENC_Reset_Status_s MHAL_VENC_Reset_Status_t;

struct MHAL_VENC_RESET_CB_s
{
    MHAL_VENC_Version_t stVerCtl;
    void (*ResetCB)(int, void *);
};

typedef struct MHAL_VENC_RESET_CB_s MHAL_VENC_RESET_CB_t;

struct MHAL_VENC_DevReset_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_ResetResult_e eResetResult;
};

typedef struct MHAL_VENC_DevReset_s MHAL_VENC_DevReset_t;

struct MHAL_VENC_DevPreReset_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_PreResetResult_e ePreResetResult;
};

typedef struct MHAL_VENC_DevPreReset_s MHAL_VENC_DevPreReset_t;

struct MHAL_VENC_DevSupport_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bDevSupport;
};

typedef struct MHAL_VENC_DevSupport_s MHAL_VENC_DevSupport_t;

struct MHAL_VENC_BaseAddr_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U64 u64BaseAddr;
};

typedef struct MHAL_VENC_BaseAddr_s MHAL_VENC_BaseAddr_t;

struct MHAL_VENC_MMA_CB_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_S32 (*AllocMma)(MHAL_VENC_INST_HANDLE, MS_U8 *, MS_U8 *, MS_U32, MS_U64 *);
    MS_S32 (*FreeMma)(MHAL_VENC_INST_HANDLE, MS_U64);
    void *(*Map)(MS_U64, MS_U32, MS_BOOL);
    void (*Unmap)(void *);
    MS_S32 (*Flush)(void *, MS_U32);
    MS_S32 (*GetMMaHeapName)(MS_U8 *, MS_U32, MS_U32, MS_U32);
    MS_S32 (*SetMiuProtectMMa)(MS_U8 *, MS_U32 *, MS_U32, MS_BOOL);
};

typedef struct MHAL_VENC_MMA_CB_s MHAL_VENC_MMA_CB_t;

struct MHAL_VENC_ParamSplit_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bSplitEnable;
    MS_U32 u32SliceRowCount;
    MS_BOOL bSliceIrqEnable;
};

typedef struct MHAL_VENC_ParamSplit_s MHAL_VENC_ParamSplit_t;

struct MHAL_VENC_ParamH264Trans_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32IntraTransMode;
    MS_U32 u32InterTransMode;
    MS_S32 s32ChromaQpIndexOffset;
};

typedef struct MHAL_VENC_ParamH264Trans_s MHAL_VENC_ParamH264Trans_t;

struct MHAL_VENC_ParamH264Entropy_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32EntropyEncModeI;
    MS_U32 u32EntropyEncModeP;
};

typedef struct MHAL_VENC_ParamH264Entropy_s MHAL_VENC_ParamH264Entropy_t;

struct MHAL_VENC_ParamH264Profile_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_264_Profile_e eProfile;
};

typedef struct MHAL_VENC_ParamH264Profile_s MHAL_VENC_ParamH264Profile_t;

struct MHAL_VENC_ParamH264Dblk_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 disable_deblocking_filter_idc;
    MS_S32 slice_alpha_c0_offset_div2;
    MS_S32 slice_beta_offset_div2;
};

typedef struct MHAL_VENC_ParamH264Dblk_s MHAL_VENC_ParamH264Dblk_t;

struct MHAL_VENC_ParamH264VuiAspectRatio_s
{
    MS_U8 u8AspectRatioInfoPresentFlag;
    MS_U8 u8AspectRatioIdc;
    MS_U8 u8OverscanInfoPresentFlag;
    MS_U8 u8OverscanAppropriateFlag;
    MS_U16 u16SarWidth;
    MS_U16 u16SarHeight;
};

typedef struct MHAL_VENC_ParamH264VuiAspectRatio_s MHAL_VENC_ParamH264VuiAspectRatio_t;

struct MHAL_VENC_ParamH264VuiTimeInfo_s
{
    MS_U8 u8TimingInfoPresentFlag;
    MS_U8 u8FixedFrameRateFlag;
    MS_U32 u32NumUnitsInTick;
    MS_U32 u32TimeScale;
};

typedef struct MHAL_VENC_ParamH264VuiTimeInfo_s MHAL_VENC_ParamH264VuiTimeInfo_t;

struct MHAL_VENC_ParamH264VideoSignal_s
{
    MS_U8 u8VideoSignalTypePresentFlag;
    MS_U8 u8VideoFormat;
    MS_U8 u8VideoFullRangeFlag;
    MS_U8 u8ColourDescriptionPresentFlag;
    MS_U8 u8ColourPrimaries;
    MS_U8 u8TransferCharacteristics;
    MS_U8 u8MatrixCoefficients;
};

typedef struct MHAL_VENC_ParamH264VideoSignal_s MHAL_VENC_ParamH264VuiVideoSignal_t;

struct MHAL_VENC_ParamH264VuiHrd_s
{
    MS_U8 u8HrdParametersPresentFlag;
    MS_U8 u8CpbCntMinus1;
    MS_U32 u32BitRateScale;
    MS_U32 u32CpbSizeScale;
    MS_U32 u32BitRateValueMinus1[4];
    MS_U32 u32CpbSizeValueMinus1[4];
    MS_U8 u8CbrFlag[4];
    MS_U32 u32InitialCpbRemovalDelayLengthMinus1;
    MS_U32 u32CpbRemovalDelayLengthMinus1;
    MS_U32 u32DpbOutputDelayLengthMinus1;
};

typedef struct MHAL_VENC_ParamH264VuiHrd_s MHAL_VENC_ParamH264VuiHrd_t;

struct MHAL_VENC_ParamH264VuiBitStreamRestriction_s
{
    MS_U8 u8BitSreamRstrictionFlag;
    MS_U8 u8MotionVectorsOverPicBoundariesFlag;
    MS_U32 u32MaxBytesPerPicDenom;
    MS_U32 u32MaxBitsPerMbDenom;
};

typedef struct MHAL_VENC_ParamH264VuiBitStreamRestriction_s MHAL_VENC_ParamH264VuiBitStreamRestriction_t;

struct MHAL_VENC_ParamH264Vui_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_ParamH264VuiAspectRatio_t stVuiAspectRatio;
    MHAL_VENC_ParamH264VuiTimeInfo_t stVuiTimeInfo;
    MHAL_VENC_ParamH264VuiVideoSignal_t stVuiVideoSignal;
    MHAL_VENC_ParamH264VuiHrd_t stVuiNalHrd;
    MS_U8 u8LowDelayHrdFlag;
    MHAL_VENC_ParamH264VuiBitStreamRestriction_t stBitStreamRestriction;
};

typedef struct MHAL_VENC_ParamH264Vui_s MHAL_VENC_ParamH264Vui_t;

struct MHAL_VENC_RoiBgFrameRate_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32SrcFrmRate;
    MS_U32 u32DstFrmRate;
};

typedef struct MHAL_VENC_RoiBgFrameRate_s MHAL_VENC_RoiBgFrameRate_t;

struct MHAL_VENC_RoiArea_s
{
    MS_U32 u32Index;
    MS_BOOL bEnable;
    MS_BOOL bAbsQp;
    MS_S32 s32Qp;
    MHAL_VENC_Rect_t stRect;
};

typedef struct MHAL_VENC_RoiArea_s MHAL_VENC_RoiArea_t;

struct MHAL_VENC_QpMap_s
{
    MS_BOOL bEnable;
    MS_BOOL bAbsQp;
    MS_BOOL bEnableMode;
    MS_BOOL bEnableLamda;
    MS_BOOL bEnableCoffDrop;
    MS_S8 QpMapEntry[15];
    MS_S8 *pQpMap;
};

typedef struct MHAL_VENC_QpMap_s MHAL_VENC_QpMap_t;

struct MHAL_VENC_SmartVideoCoding_s
{
    MS_BOOL bEnable;
    MS_U8 u8StrengthI;
    MS_U8 u8StrengthP;
    MS_U8 u8RectCount;
    MHAL_VENC_Rect_t stRect[16];
};

typedef struct MHAL_VENC_SmartVideoCoding_s MHAL_VENC_SmartVideoCoding_t;

struct MHAL_VENC_RoiCfg_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_RoiMode_e eRoiMode;
    union
    {
        MHAL_VENC_RoiArea_t stAttrRoiArea;
        MHAL_VENC_QpMap_t stAttrQpMap;
        MHAL_VENC_RoiBgFrameRate_t RoiBgCtl;
        MHAL_VENC_SmartVideoCoding_t stSmartVideoCoding;
    };
};

typedef struct MHAL_VENC_RoiCfg_s MHAL_VENC_RoiCfg_t;

struct MHAL_VENC_CustomerMapBuf_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_Buffer_t tCustomerMap;
};

typedef struct MHAL_VENC_CustomerMapBuf_s MHAL_VENC_CustomerMapBuf_t;

struct MHAL_VENC_ParamRef_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32Base;
    MS_U32 u32Enhance;
    MS_BOOL bEnablePred;
    MS_U32 u32RefLayerMode;
};

typedef struct MHAL_VENC_ParamRef_s MHAL_VENC_ParamRef_t;

struct MHAL_VENC_ParamH265Dblk_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 disable_deblocking_filter_idc;
    MS_S32 slice_tc_offset_div2;
    MS_S32 slice_beta_offset_div2;
};

typedef struct MHAL_VENC_ParamH265Dblk_s MHAL_VENC_ParamH265Dblk_t;

struct MHAL_VENC_ParamH265Trans_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32IntraTransMode;
    MS_U32 u32InterTransMode;
    MS_S32 s32ChromaQpIndexOffset;
    MS_S32 s32CbQpOffset;
    MS_S32 s32CrQpOffset;
};

typedef struct MHAL_VENC_ParamH265Trans_s MHAL_VENC_ParamH265Trans_t;

struct MHAL_VENC_ParamH265VuiAspectRatio_s
{
    MS_U8 u8AspectRatioInfoPresentFlag;
    MS_U8 u8AspectRatioIdc;
    MS_U8 u8OverscanInfoPresentFlag;
    MS_U8 u8OverscanAppropriateFlag;
    MS_U16 u16SarWidth;
    MS_U16 u16SarHeight;
};

typedef struct MHAL_VENC_ParamH265VuiAspectRatio_s MHAL_VENC_ParamH265VuiAspectRatio_t;

struct MHAL_VENC_ParamH265SubLayerHrd_s
{
    MS_U32 u32BitRateValueMinus1[4];
    MS_U32 u32CpbSizeValueMinus1[4];
    MS_U32 u32CpbSizeDuValuMinus1[4];
    MS_U32 u32BitRateDuValueMinus1[4];
    MS_U8 u8CbrFlag[4];
};

typedef struct MHAL_VENC_ParamH265SubLayerHrd_s MHAL_VENC_ParamH265SubLayerHrd_t;

struct MHAL_VENC_ParamH265VuiHrd_s
{
    MS_U8 u8NalHrdParametersPresentFlag;
    MS_U8 u8VclHrdParametersPresentFlag;
    MS_U8 u8SubPicHrdParamsPresentFlag;
    MS_U32 u32TickDivisorMinus2;
    MS_U32 u32DuCpbRemovalDelayIncrementLengthMinus1;
    MS_U8 u8SubPicCpbParamsInPicTimingSeiFlag;
    MS_U32 u32DpbOutputDelayDuLengthMinus1;
    MS_U32 u32BitRateScale;
    MS_U32 u32CpbSizeScale;
    MS_U32 u32cpbSizeDuScale;
    MS_U32 u32InitialCpbRemovalDelayLengthMinus1;
    MS_U32 u32AuCpbRemovalDelayLengthMinus1;
    MS_U32 u32DpbOutputDelayLengthMinus1;
    MS_U8 u8FixedPicRateGeneralFlag[4];
    MS_U8 u8FixedPicRateWithinCvsFlag[4];
    MS_U32 u32ElementalDurationInTcMinus1[4];
    MS_U8 u8LowDelayHrdFlag[4];
    MS_U32 u32CpbCntMinus1[4];
    MHAL_VENC_ParamH265SubLayerHrd_t stSubLayerNalHrd;
    MHAL_VENC_ParamH265SubLayerHrd_t stSubLayerVclHrd;
};

typedef struct MHAL_VENC_ParamH265VuiHrd_s MHAL_VENC_ParamH265VuiHrd_t;

struct MHAL_VENC_ParamH265VuiBitStreamRestriction_s
{
    MS_U8 u8BitSreamRstrictionFlag;
    MS_U8 u8TilesFixedStructureFlag;
    MS_U8 u8MotionVectorsOverPicBoundariesFlag;
    MS_U8 u8RestrictedRefPicListsFlag;
    MS_U32 u32MinSpatialSegmentationIdc;
    MS_U32 u32MaxBytesPerPicDenom;
    MS_U32 u32MaxBitsPerCuDenom;
};

typedef struct MHAL_VENC_ParamH265VuiBitStreamRestriction_s MHAL_VENC_ParamH265VuiBitStreamRestriction_t;

struct MHAL_VENC_ParamH265VuiTimeInfo_s
{
    MS_U8 u8TimingInfoPresentFlag;
    MS_U32 u32NumUnitsInTick;
    MS_U32 u32TimeScale;
    MS_U8 u8PocProportionalToTimingFlag;
    MS_U32 u32NumTicksPocDiffOneMinus1;
    MS_U8 u8HrdParametersPresentFlag;
};

typedef struct MHAL_VENC_ParamH265VuiTimeInfo_s MHAL_VENC_ParamH265VuiTimeInfo_t;

struct MHAL_VENC_ParamH265VideoSignal_s
{
    MS_U8 u8VideoSignalTypePresentFlag;
    MS_U8 u8VideoFormat;
    MS_U8 u8VideoFullRangeFlag;
    MS_U8 u8ColourDescriptionPresentFlag;
    MS_U8 u8ColourPrimaries;
    MS_U8 u8TransferCharacteristics;
    MS_U8 u8MatrixCoefficients;
};

typedef struct MHAL_VENC_ParamH265VideoSignal_s MHAL_VENC_ParamH265VuiVideoSignal_t;

struct MHAL_VENC_ParamH265Vui_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_ParamH265VuiAspectRatio_t stVuiAspectRatio;
    MHAL_VENC_ParamH265VuiTimeInfo_t stVuiTimeInfo;
    MHAL_VENC_ParamH265VuiVideoSignal_t stVuiVideoSignal;
    MHAL_VENC_ParamH265VuiHrd_t stVuiHrd;
    MHAL_VENC_ParamH265VuiBitStreamRestriction_t stBitStreamRestriction;
};

typedef struct MHAL_VENC_ParamH265Vui_s MHAL_VENC_ParamH265Vui_t;

struct MHAL_VENC_H264Cbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32BitRate;
    MS_U32 u32FluctuateLevel;
};

typedef struct MHAL_VENC_H264Cbr_s MHAL_VENC_H264Cbr_t;

struct MHAL_VENC_H264Vbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H264Vbr_s MHAL_VENC_H264Vbr_t;

struct MHAL_VENC_H264Avbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H264Avbr_s MHAL_VENC_H264Avbr_t;

struct MHAL_VENC_H264Ubr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H264Ubr_s MHAL_VENC_H264Ubr_t;

struct MHAL_VENC_H264FixQp_s
{
    MS_U32 u32Gop;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32IQp;
    MS_U32 u32PQp;
};

typedef struct MHAL_VENC_H264FixQp_s MHAL_VENC_H264FixQp_t;

struct MHAL_VENC_MjpegFixQp_s
{
    MS_U32 u32Qfactor;
    MS_U8 u8YQt[64];
    MS_U8 u8CbCrQt[64];
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
};

typedef struct MHAL_VENC_MjpegFixQp_s MHAL_VENC_MjpegFixQp_t;

struct MHAL_VENC_MjpegCbr_s
{
    MS_U32 u32BitRate;
    MS_U8 u8YQt[64];
    MS_U8 u8CbCrQt[64];
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxQfactor;
    MS_U32 u32MinQfactor;
};

typedef struct MHAL_VENC_MjpegCbr_s MHAL_VENC_MjpegCbr_t;

struct MHAL_VENC_MjpegVbr_s
{
    MS_U32 u32MaxBitRate;
    MS_U8 u8YQt[64];
    MS_U8 u8CbCrQt[64];
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxQfactor;
    MS_U32 u32MinQfactor;
    MS_S32 s32ChangePos;
};

typedef struct MHAL_VENC_MjpegVbr_s MHAL_VENC_MjpegVbr_t;

struct MHAL_VENC_H265Cbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32BitRate;
    MS_U32 u32FluctuateLevel;
};

typedef struct MHAL_VENC_H265Cbr_s MHAL_VENC_H265Cbr_t;

struct MHAL_VENC_H265Vbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H265Vbr_s MHAL_VENC_H265Vbr_t;

struct MHAL_VENC_H265Avbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H265Avbr_s MHAL_VENC_H265Avbr_t;

struct MHAL_VENC_UserRcFrameParam_s
{
    MS_U8 u8FrameQP;
    MS_U32 u32PicTargetBits;
};

typedef struct MHAL_VENC_UserRcFrameParam_s MHAL_VENC_UserRcFrameParam_t;

struct MHAL_VENC_H265Ubr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H265Ubr_s MHAL_VENC_H265Ubr_t;

struct MHAL_VENC_H265FixQp_s
{
    MS_U32 u32Gop;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32IQp;
    MS_U32 u32PQp;
};

typedef struct MHAL_VENC_H265FixQp_s MHAL_VENC_H265FixQp_t;

struct MHAL_VENC_RcInfo_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_RCMode_e eRcMode;
    union
    {
        MHAL_VENC_H264Cbr_t stAttrH264Cbr;
        MHAL_VENC_H264Vbr_t stAttrH264Vbr;
        MHAL_VENC_H264Avbr_t stAttrH264Avbr;
        MHAL_VENC_H264Ubr_t stAttrH264Ubr;
        MHAL_VENC_H264FixQp_t stAttrH264FixQp;
        MHAL_VENC_H265Cbr_t stAttrH265Cbr;
        MHAL_VENC_H265Vbr_t stAttrH265Vbr;
        MHAL_VENC_H265Avbr_t stAttrH265Avbr;
        MHAL_VENC_H265Ubr_t stAttrH265Ubr;
        MHAL_VENC_H265FixQp_t stAttrH265FixQp;
        MHAL_VENC_MjpegFixQp_t stAttrMJPGFixQp;
        MHAL_VENC_MjpegCbr_t stAttrMJPGCbr;
        MHAL_VENC_MjpegVbr_t stAttrMJPGVbr;
    };
    MS_U32 au32ThrdI[1];
    MS_U32 au32ThrdP[1];
    MS_U32 u32RowQpDelta;
    MS_U8 *pu8PerceptureQpMap;
};

typedef struct MHAL_VENC_RcInfo_s MHAL_VENC_RcInfo_t;

struct MHAL_VENC_ParamH264Cbr_s
{
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
    MS_S32 s32IPQPDelta;
    MS_U32 u32MaxIQp;
    MS_U32 u32MinIQp;
    MS_U32 u32MaxIPProp;
    MS_U32 u32MaxISize;
    MS_U32 u32MaxPSize;
};

typedef struct MHAL_VENC_ParamH264Cbr_s MHAL_VENC_ParamH264Cbr_t;

struct MHAL_VENC_ParamH264Vbr_s
{
    MS_S32 s32IPQPDelta;
    MS_S32 s32ChangePos;
    MS_U32 u32MinIQP;
    MS_U32 u32MaxIPProp;
    MS_U32 u32MaxIQP;
    MS_U32 u32MaxISize;
    MS_U32 u32MaxPSize;
};

typedef struct MHAL_VENC_ParamH264Vbr_s MHAL_VENC_ParamH264Vbr_t;

struct MHAL_VENC_ParamH264Avbr_s
{
    MS_S32 s32IPQPDelta;
    MS_S32 s32ChangePos;
    MS_U32 u32MinIQP;
    MS_U32 u32MaxIPProp;
    MS_U32 u32MaxIQP;
    MS_U32 u32MaxISize;
    MS_U32 u32MaxPSize;
    MS_U32 u32MinStillPercent;
    MS_U32 u32MaxStillQp;
    MS_U32 u32MotionSensitivity;
};

typedef struct MHAL_VENC_ParamH264Avbr_s MHAL_VENC_ParamH264Avbr_t;

struct MHAL_VENC_ParamH265Cbr_s
{
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
    MS_S32 s32IPQPDelta;
    MS_U32 u32MaxIQp;
    MS_U32 u32MinIQp;
    MS_U32 u32MaxIPProp;
    MS_U32 u32MaxISize;
    MS_U32 u32MaxPSize;
};

typedef struct MHAL_VENC_ParamH265Cbr_s MHAL_VENC_ParamH265Cbr_t;

struct MHAL_VENC_ParamH265Vbr_s
{
    MS_S32 s32IPQPDelta;
    MS_S32 s32ChangePos;
    MS_U32 u32MinIQP;
    MS_U32 u32MaxIPProp;
    MS_U32 u32MaxIQP;
    MS_U32 u32MaxISize;
    MS_U32 u32MaxPSize;
};

typedef struct MHAL_VENC_ParamH265Vbr_s MHAL_VENC_ParamH265Vbr_t;

struct MHAL_VENC_ParamH265Avbr_s
{
    MS_S32 s32IPQPDelta;
    MS_S32 s32ChangePos;
    MS_U32 u32MinIQP;
    MS_U32 u32MaxIPProp;
    MS_U32 u32MaxIQP;
    MS_U32 u32MaxISize;
    MS_U32 u32MaxPSize;
    MS_U32 u32MinStillPercent;
    MS_U32 u32MaxStillQp;
    MS_U32 u32MotionSensitivity;
};

typedef struct MHAL_VENC_ParamH265Avbr_s MHAL_VENC_ParamH265Avbr_t;

struct MHAL_VENC_ParamRcInfo_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_ParamRCMode_e eRcMode;
    union
    {
        MHAL_VENC_ParamH264Cbr_t stParamH264Cbr;
        MHAL_VENC_ParamH264Vbr_t stParamH264Vbr;
        MHAL_VENC_ParamH264Avbr_t stParamH264Avbr;
        MHAL_VENC_ParamH265Cbr_t stParamH265Cbr;
        MHAL_VENC_ParamH265Vbr_t stParamH265Vbr;
        MHAL_VENC_ParamH265Avbr_t stParamH265Avbr;
    };
};

typedef struct MHAL_VENC_ParamRcInfo_s MHAL_VENC_ParamRcInfo_t;

struct MHAL_VENC_RestartInterval_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U16 u32RestartIntervalRowCount;
    MS_BOOL bRstIrqEnable;
};

typedef struct MHAL_VENC_RestartInterval_s MHAL_VENC_RestartInterval_t;

struct MHAL_VENC_CropCfg_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
    MHAL_VENC_Rect_t stRect;
};

typedef struct MHAL_VENC_CropCfg_s MHAL_VENC_CropCfg_t;

struct MHAL_VENC_UserData_t
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U8 *pu8Data;
    MS_U32 u32Len;
};

typedef struct MHAL_VENC_UserData_t MHAL_VENC_UserData_t;

struct MHAL_VENC_FrameCfg_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_S8 s8QpOffset;
    MS_U32 u32IFrmSizeThr;
    MS_U32 u32PFrmSizeThr;
};

typedef struct MHAL_VENC_FrameCfg_s MHAL_VENC_FrameCfg_t;

struct MHAL_VENC_EnableIdr_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
};

typedef struct MHAL_VENC_EnableIdr_s MHAL_VENC_EnableIdr_t;

struct MHAL_VENC_InternalBuf_s
{
    MHAL_VENC_Version_t stVerCtl;
    void *pIntrAlVirBuf;
    MS_U64 phyIntrAlPhyBuf;
    MS_U32 u32IntrAlBufSize;
    MS_U64 phyIntrRefPhyBuf;
    MS_U32 u32IntrRefBufSize;
    MS_U32 u32RefBufNum;
    MHAL_VENC_Buffer_t stRefBuf[6];
    MHAL_VENC_Buffer_t stMfcodec;
    MHAL_VENC_Buffer_t stOutputEsRringBuf;
};

typedef struct MHAL_VENC_InternalBuf_s MHAL_VENC_InternalBuf_t;

struct MHAL_VENC_JpeHeaderRemove_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
};

typedef struct MHAL_VENC_JpeHeaderRemove_s MHAL_VENC_JpeHeaderRemove_t;

typedef enum
{
    E_MHAL_VENC_REF_TYPE_BASE_IDR = 0,
    E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR = 1,
    E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE = 2,
    E_MHAL_VENC_REF_TYPE_BASE_P_REFBYENHANCE = 3,
    E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE = 4,
    E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF = 5,
    E_MHAL_VENC_REF_TYPE_MAX = 6,
} MHAL_VENC_REF_TYPE_e;

struct MHAL_VENC_FrameInfo_s
{
    MS_U32 u32HeaderSize;
    MS_U32 u32Psnr;
    MS_U32 u32MseMul256;
    MS_U64 u64Sse;
    VOID *pDumpInfo;
    MS_U32 u32IntraCount;
    MS_U32 u32InterCount;
    MS_U32 u32SkipCount;
    MS_U32 u32MergeCount;
    MHAL_VENC_REF_TYPE_e eRefType;
    MS_S32 s32Poc;
    MS_U8 u8PicQp;
    MS_U16 u16SadResult[16];
    MS_U32 u32DropCnt;
    MS_U8 u8SclFrmIdx;
};

typedef struct MHAL_VENC_FrameInfo_s MHAL_VENC_FrameInfo_t;

struct MHAL_VENC_InOutBuf_s
{
    MHAL_VENC_Version_t stVerCtl;
    void *pCmdQ;
    MS_BOOL bRequestI;
    MHAL_VENC_InputMode_e eInputMode;
    MS_U16 u16RingBufHeight;
    MS_U16 u16FrameIdx;
    MS_U32 u32SourceSeqNum;
    MS_U16 u16RingBufStartline;
    MS_U16 u16InputSource;
    MS_U64 phyInputYUVBuf1;
    MS_U64 u64phyInputYUVBuf1End;
    MS_U32 u32InputYUVBuf1Size;
    MS_U32 u32InputYUVBuf1Stride;
    MS_U64 phyInputYUVBuf2;
    MS_U64 u64phyInputYUVBuf2End;
    MS_U32 u32InputYUVBuf2Size;
    MS_U32 u32InputYUVBuf2Stride;
    MS_U64 phyOutputBuf;
    void *pVirtOutputBuf;
    MS_U32 u32OutputBufSize;
    MHAL_VENC_REF_TYPE_e eRefType;
    MS_U32 u32Gradient;
    MS_BOOL bForceSkip;
    MS_U8 u8HskMode;
    MHAL_VENC_UserRcFrameParam_t stUserRcFrame;
    MHAL_VENC_ImiInfo_t stImiInfo;
    MHAL_VENC_Buffer_t stInputCompressHeaderBuf[2];
    MHAL_VENC_Buffer_t stOutputYuvBuf[2];
    MHAL_VENC_Resoluton_t stOutputYuvResolution;
};

typedef struct MHAL_VENC_InOutBuf_s MHAL_VENC_InOutBuf_t;

typedef enum
{
    E_MHAL_VENC_Result_DEFAULT = 0,
    E_MHAL_VENC_Result_Requset_I = 1,
    E_MHAL_VENC_Result_INPUT_RING_OVERFLOW = 8388608,
} MHAL_VENC_EncResultStatus_e;

struct MHAL_VENC_EncResult_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_EncResultStatus_e eStatus;
    MS_U64 phyOutputBuf;
    MS_U32 u32OutputBufUsed;
    VOID *pUserPtr;
    MHAL_VENC_FrameInfo_t stFrameInfo;
};

typedef struct MHAL_VENC_EncResult_s MHAL_VENC_EncResult_t;

struct MHAL_VENC_InputBufAlign_s
{
    MS_U32 u32AlignBufW;
    MS_U32 u32AlignBufH;
    MS_U32 u16AlignRingBufHeight;
};

typedef struct MHAL_VENC_InputBufAlign_s MHAL_VENC_InputBufAlign_t;

struct MHAL_VENC_ResolutionAlign_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32AlignW;
    MS_U32 u32AlignH;
    MS_U32 u32AlignCropX;
    MS_U32 u32AlignCropY;
    MS_U32 u32AlignCropW;
    MS_U32 u32AlignCropH;
    MS_U32 u32AlignBufW;
    MS_U32 u32AlignBufH;
    MHAL_VENC_InputBufAlign_t tInputNormal;
    MHAL_VENC_InputBufAlign_t tInputNormal422;
    MHAL_VENC_InputBufAlign_t tInputRing;
    MHAL_VENC_InputBufAlign_t tInputIMI;
    MHAL_VENC_InputBufAlign_t tInputRing422;
    MHAL_VENC_InputBufAlign_t tInputIMI422;
};

typedef struct MHAL_VENC_ResolutionAlign_s MHAL_VENC_ResolutionAlign_t;

struct MHAL_VENC_ResolutionSpec_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32MinWidth;
    MS_U32 u32MinHeight;
    MS_U32 u32MaxWidth;
    MS_U32 u32MaxPixel;
};

typedef struct MHAL_VENC_ResolutionSpec_s MHAL_VENC_ResolutionSpec_t;

struct MHAL_VENC_EarlyTerminate_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
};

typedef struct MHAL_VENC_EarlyTerminate_s MHAL_VENC_EarlyTerminate_t;

struct MHAL_VENC_DEV_SW_SPEC_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
    MS_S32 s32RelativeQpMax;
    MS_S32 s32RelativeQpMin;
};

typedef struct MHAL_VENC_DEV_SW_SPEC_s MHAL_VENC_DEV_SW_SPEC_t;

struct MHAL_VENC_RecRefRing_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
};

typedef struct MHAL_VENC_RecRefRing_s MHAL_VENC_RecRefRing_t;

struct MHAL_VENC_IntraRefresh_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
    MS_U32 u32RefreshLineNum;
    MS_U32 u32ReqIQp;
};

typedef struct MHAL_VENC_IntraRefresh_s MHAL_VENC_IntraRefresh_t;

struct MHAL_VENC_ParamCustomer_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_Customer_CMD_e eCustomerCmd;
    union
    {
        MS_BOOL bHeaderForce16Align;
    };
};

typedef struct MHAL_VENC_ParamCustomer_s MHAL_VENC_ParamCustomer_t;

struct MHAL_VENC_FlushCacheCfg_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_S32 (*pFlushCacheCb)(VOID *, MS_U32);
};

typedef struct MHAL_VENC_FlushCacheCfg_s MHAL_VENC_FlushCacheCfg_t;

struct MHAL_VENC_EncStatus_s
{
    MHAL_VENC_IrqStatus_e eEncSts;
    MS_U64 phyCurrInBuf;
    MS_U64 phyCurrOutBuf;
    MS_U32 u32CurrOutBufSize;
    MHAL_VENC_INST_HANDLE phInst;
    MS_U8 u8PicQp;
};

typedef struct MHAL_VENC_EncStatus_s MHAL_VENC_EncStatus_t;

struct MHAL_VENC_AddOutBuf_s
{
    MS_U64 phyOutBuff;
    MS_U32 u32OutBuffSize;
};

typedef struct MHAL_VENC_AddOutBuf_s MHAL_VENC_AddOutBuf_t;

struct MHAL_VENC_InPutMode_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_InputMode_e eInputMode;
    MHAL_VENC_RingBufferMode_e eBufMode;
};

typedef struct MHAL_VENC_InPutMode_s MHAL_VENC_InPutMode_t;

struct MHAL_VENC_MD_INFO_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U16 u16SadRangeRatio[16];
};

typedef struct MHAL_VENC_MD_INFO_s MHAL_VENC_MD_INFO_t;

struct MHAL_VENC_NextFrameAttr_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_REF_TYPE_e eFrameType;
    MS_U32 u32FrameIdx;
    MS_BOOL bLTRFrame;
};

typedef struct MHAL_VENC_NextFrameAttr_s MHAL_VENC_NextFrameAttr_t;

struct MHAL_VENC_SAD_CFG_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
    MHAL_VENC_Scale_Down_Ratio_e eHScaleDownRatio;
    MHAL_VENC_Scale_Down_Ratio_e eVScaleDownRatio;
};

typedef struct MHAL_VENC_SAD_CFG_s MHAL_VENC_SAD_CFG_t;

struct MHAL_VENC_Drv_s
{
    MS_S32 (*CreateDevice)(MS_U32, MHAL_VENC_DEV_HANDLE *);
    MS_S32 (*DestroyDevice)(MHAL_VENC_DEV_HANDLE);
    MS_S32 (*SetDevConfig)(MHAL_VENC_DEV_HANDLE, MHAL_VENC_IDX, MHAL_VENC_Param_t *);
    MS_S32 (*GetDevConfig)(MHAL_VENC_DEV_HANDLE, MHAL_VENC_IDX, MHAL_VENC_Param_t *);
    MS_S32 (*CreateInstance)(MHAL_VENC_DEV_HANDLE, MHAL_VENC_INST_HANDLE *);
    MS_S32 (*DestroyInstance)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*SetParam)(MHAL_VENC_INST_HANDLE, MHAL_VENC_IDX, MHAL_VENC_Param_t *);
    MS_S32 (*GetParam)(MHAL_VENC_INST_HANDLE, MHAL_VENC_IDX, MHAL_VENC_Param_t *);
    MS_S32 (*EncodeOneFrame)(MHAL_VENC_INST_HANDLE, MHAL_VENC_InOutBuf_t *);
    MS_S32 (*EncodeDone)(MHAL_VENC_INST_HANDLE, MHAL_VENC_EncResult_t *);
    MS_S32 (*EncodeCancel)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*EncodeAddOutBuff)(MHAL_VENC_DEV_HANDLE, MHAL_VENC_AddOutBuf_t *);
    MS_S32 (*QueryBufSize)(MHAL_VENC_INST_HANDLE, MHAL_VENC_InternalBuf_t *);
    MS_S32 (*GetEngStatus)(MHAL_VENC_DEV_HANDLE, MHAL_VENC_EncStatus_t *);
    MS_S32 (*CheckInstanceStatus)(MHAL_VENC_INST_HANDLE, MHAL_VENC_InstanceStatus_e *);
    MS_S32 (*BarrierOneFrame)(MHAL_VENC_INST_HANDLE);
    MS_S32 (*ReleaseFrame)(MHAL_VENC_INST_HANDLE, MHAL_VENC_Buffer_t *);
};

typedef struct MHAL_VENC_Drv_s MHAL_VENC_Drv_t;

#endif
