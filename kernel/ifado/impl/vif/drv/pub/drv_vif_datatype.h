#ifndef _IMPL_VIF_DRV_PUB_DRV_VIF_DATATYPE_H_
#define _IMPL_VIF_DRV_PUB_DRV_VIF_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct DRV_VIF_SensorCfg_s
{
    MI_SYS_FrameScanMode_e eScanMode;
};

typedef struct DRV_VIF_SensorCfg_s DRV_VIF_SensorCfg_t;

typedef enum
{
    E_DRV_VIF_RES_INPUT = 0,
    E_DRV_VIF_RES_CHN = 1,
    E_DRV_VIF_RES_OUTPUT = 2,
    E_DRV_VIF_RES_MAX = 3,
} DRV_VIF_ResType_e;

typedef enum
{
    E_DRV_VIF_FRAMERATE_FULL = 0,
    E_DRV_VIF_FRAMERATE_HALF = 1,
    E_DRV_VIF_FRAMERATE_QUARTER = 2,
    E_DRV_VIF_FRAMERATE_OCTANT = 3,
    E_DRV_VIF_FRAMERATE_THREE_QUARTERS = 4,
    E_DRV_VIF_FRAMERATE_MANUAL = 5,
    E_DRV_VIF_FRAMERATE_MAX = 6,
} DRV_VIF_FrameRate_e;

typedef enum
{
    E_VIF_BUF_EMPTY = 0,
    E_VIF_BUF_FILLING = 1,
    E_VIF_BUF_READY = 2,
    E_VIF_BUF_INVALID = 3,
    E_VIF_BUF_SKIP = 4,
    E_VIF_BUF_DROP = 5,
} DRV_VIF_BufStatus_e;

typedef enum
{
    E_VIF_EVENT_FRAME_START = 0,
    E_VIF_EVENT_FRAME_END = 1,
    E_VIF_EVENT_LINE_COUNT_HIT0 = 2,
    E_VIF_EVENT_LINE_COUNT_HIT1 = 3,
    E_VIF_EVENT_FIFO_FULL = 4,
    E_VIF_EVENT_MAX = 5,
} DRV_VIF_EventType_e;

typedef enum
{
    E_VIF_FRAME_EVENT_WDMA_FRAME_START = 0,
    E_VIF_FRAME_EVENT_WDMA_DONE = 1,
    E_VIF_FRAME_EVENT_WDMA_LINE_CNT = 2,
    E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE = 3,
    E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC = 4,
    E_VIF_FRAME_EVENT_MAX = 5,
} DRV_VIF_FrameEventType_e;

typedef enum
{
    E_VIF_CHN_INFO_FRAME = 0,
    E_VIF_CHN_INFO_WORK_STATUS = 1,
    E_VIF_CHN_INFO_TYPE_MAX = 2,
} DRV_VIF_ChnInfoType_e;

typedef enum
{
    E_VIF_CHN_DATA_TYPE_PIXEL = 0,
    E_VIF_CHN_DATA_TYPE_AF = 1,
    E_VIF_CHN_DATA_TYPE_GYRO = 2,
    E_VIF_CHN_DATA_TYPE_MAX = 3,
} DRV_VIF_ChnDataType_e;

typedef enum
{
    E_VIF_OUTPUT_DATA_TYPE_PIXEL = 0,
    E_VIF_OUTPUT_DATA_TYPE_AF = 1,
    E_VIF_OUTPUT_DATA_TYPE_GYRO = 2,
    E_VIF_OUTPUT_DATA_TYPE_AE_STAT = 3,
    E_VIF_OUTPUT_DATA_TYPE_AWB_STAT = 4,
    E_VIF_OUTPUT_DATA_TYPE_MAX = 5,
} DRV_VIF_OutputDataType_e;

typedef enum
{
    E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE = 0,
    E_DRV_VIF_OUTPUT_TYPE_FRAME_STA = 1,
    E_DRV_VIF_OUTPUT_TYPE_REAL_ISP = 2,
    E_DRV_VIF_OUTPUT_TYPE_REAL_SCL = 3,
    E_DRV_VIF_OUTPUT_TYPE_MAX = 4,
} DRV_VIF_OutputType_e;

typedef enum
{
    E_VIF_INPUT_STATUS_INVAILD = 0,
    E_VIF_INPUT_STATUS_READY = 1,
    E_VIF_INPUT_STATUS_WORKING = 2,
    E_VIF_INPUT_STATUS_MAX = 3,
} DRV_VIF_InputStatus_e;

typedef enum
{
    E_VIF_OUTPUT_STATUS_INVAILD = 0,
    E_VIF_OUTPUT_STATUS_READY = 1,
    E_VIF_OUTPUT_STATUS_WORKING = 2,
    E_VIF_OUTPUT_STATUS_MAX = 3,
} DRV_VIF_OutputStatus_e;

typedef enum
{
    E_NEW_VIF_CRC_OFF = 0,
    E_NEW_VIF_CRC_FRM_LAST = 1,
    E_NEW_VIF_CRC_AFTER_FRM = 2,
    E_NEW_VIF_RGB_ONLY_CAL = 3,
} DRV_VIF_CrcMode_e;

typedef enum
{
    E_DRV_VIF_MODE_BT656 = 0,
    E_DRV_VIF_MODE_DIGITAL_CAMERA = 1,
    E_DRV_VIF_MODE_BT1120_STANDARD = 2,
    E_DRV_VIF_MODE_BT1120_INTERLEAVED = 3,
    E_DRV_VIF_MODE_MIPI = 4,
    E_DRV_VIF_MODE_LVDS = 5,
    E_DRV_VIF_MODE_PATGEN = 6,
    E_DRV_VIF_MODE_MAX = 7,
} DRV_VIF_IntfMode_e;

typedef enum
{
    E_VIF_OUTPUT_INFO_FRAME = 0,
    E_VIF_OUTPUT_INFO_OUTPUT_STATUS = 1,
    E_VIF_OUTPUT_INFO_WORK_STATUS = 2,
} DRV_VIF_OutputInfoType_e;

struct DRV_VIF_BufConf_s
{
    u64 PhyAddr;
    u32 Stride;
    MI_SYS_FieldType_e eFieldType;
    DRV_VIF_CrcMode_e eCrcMode;
    u8 CusFrameId;
    u8 u8SkipFrame;
    u8 MultiPush;
} __attribute__((packed, aligned(4)));

typedef struct DRV_VIF_BufConf_s DRV_VIF_BufConf_t;

struct DRV_VIF_WindowInfo_s
{
    MI_SYS_PixelFormat_e in_pix_format;
    MI_SYS_PixelFormat_e out_pix_format;
    MI_SYS_DataPrecision_e pixel_width;
    MI_SYS_WindowSize_t in_size;
    MI_SYS_WindowRect_t out_rect;
};

typedef struct DRV_VIF_WindowInfo_s DRV_VIF_WinInfo_t;

struct DRV_VIF_InputCap_s
{
    u32 intf_cap;
    u32 hdr_cap;
};

typedef struct DRV_VIF_InputCap_s DRV_VIF_InputCap_t;

struct DRV_VIF_ChnCap_s
{
    u32 in_pixel_cap;
    u32 out_pixel_cap;
    MI_SYS_WindowSize_t size_cap;
    MI_BOOL bCrop;
    MI_BOOL bFramerate;
    MI_BOOL bPixelShift;
};

typedef struct DRV_VIF_ChnCap_s DRV_VIF_ChnCap_t;

struct DRV_VIF_OutputCap_s
{
    DRV_VIF_OutputType_e output_type;
    u32 compress_cap;
    u32 in_pixel_cap;
    u32 out_pixel_cap;
    MI_BOOL bCrop;
    MI_BOOL bHdn;
    MI_BOOL bY2B;
    MI_BOOL bUVSwap;
    MI_BOOL bYCSwap;
    MI_BOOL bScaling;
    MI_BOOL b3ASta;
};

typedef struct DRV_VIF_OutputCap_s DRV_VIF_OutputCap_t;

struct DRV_VIF_PatGenCfg_s
{
    u32 nWidth;
    u32 nHeight;
    u32 nFps;
    u32 nFieldModeEnable;
    u8 nChn;
    u8 nEnable;
    u16 RESERVED;
    MI_SYS_PixelFormat_e eInputFmt;
};

typedef struct DRV_VIF_PatGenCfg_s DRV_VIF_PatGenCfg_t;

struct DRV_VIF_InputCfg_s
{
    DRV_VIF_IntfMode_e intf_mode;
    DRV_VIF_PatGenCfg_t patgen_cfg;
};

typedef struct DRV_VIF_InputCfg_s DRV_VIF_InputCfg_t;

struct DRV_VIF_ChnCfg_s
{
    DRV_VIF_ChnDataType_e data_type;
    DRV_VIF_WinInfo_t win_info;
    DRV_VIF_FrameRate_e frame_rate;
    u32 fps;
    u32 mask_sel;
    u32 mask_chn;
    u32 line_cnt;
    void *pPrivateData;
    void (*OnChnEvent)(u32, DRV_VIF_EventType_e, void *);
};

typedef struct DRV_VIF_ChnCfg_s DRV_VIF_ChnCfg_t;

struct DRV_VIF_OutputFrameAttr_s
{
    u32 sta_id;
    u32 sta_type_mask;
};

typedef struct DRV_VIF_OutputFrameAttr_s DRV_VIF_StaAttr_t;

struct DRV_VIF_OutputCfg_s
{
    DRV_VIF_OutputDataType_e data_type;
    MI_SYS_CompressMode_e compress_mode;
    DRV_VIF_WinInfo_t win;
    MI_BOOL field_en;
    MI_BOOL crop_en;
    DRV_VIF_StaAttr_t sta_attr;
    void *pPrivateData;
    void (*OnEventCallBack)(u32, DRV_VIF_FrameEventType_e, void *);
};

typedef struct DRV_VIF_OutputCfg_s DRV_VIF_OutputCfg_t;

struct DRV_VIF_OutputStat_s
{
    u32 nDropFrameCnt;
    u32 u32VbFail;
    u32 nReceiveWidth;
    u32 nReceiveHeight;
    u32 nOutputWidth;
    u32 nOutputHeight;
    u32 nSubOutputWidth;
    u32 nSubOutputHeight;
    u8 u8ValidCnt;
    u8 u8WdmaActive;
};

typedef struct DRV_VIF_OutputStat_s DRV_VIF_OutputStat_t;

struct DRV_VIF_FrameInfo_s
{
    u64 u64PhyAddr;
    u64 u64Pts;
    u64 u64MetaData;
    u8 bEof;
    u8 bDoubleFrame;
    u8 bOverWrite;
    u32 u32Custom;
    u32 u32DoneTime;
};

typedef struct DRV_VIF_FrameInfo_s DRV_VIF_FrameInfo_t;

#define DRV_VIF_FRAME_INFO_MAX 4

struct DRV_VIF_FrameInfoList_s
{
    u32 u32FrameNum;
    u32 u32CurrentTime;
    DRV_VIF_FrameInfo_t stFrame[DRV_VIF_FRAME_INFO_MAX];
};

typedef struct DRV_VIF_FrameInfoList_s DRV_VIF_FrameInfoList_t;

struct DRV_VIF_SensorResumeParm_s
{
    MI_U8 u8SnrPad;
    MI_BOOL bReOpen;
};

typedef struct DRV_VIF_SensorResumeParm_s DRV_VIF_SensorResumeParm_t;

#endif
