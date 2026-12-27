#ifndef _DRV_VIF_DATATYPE_H_
#define _DRV_VIF_DATATYPE_H_

typedef struct DRV_VIF_FrameInfo_s DRV_VIF_FrameInfo_t;
typedef struct DRV_VIF_SensorCfg_s DRV_VIF_SensorCfg_t;
typedef struct DRV_VIF_SensorResumeParm_s DRV_VIF_SensorResumeParm_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
typedef struct DRV_VIF_BufConf_s VifBufConf_t;
typedef struct DRV_VIF_ChnCap_s VifChnCap_t;
typedef struct DRV_VIF_ChnCfg_s VifChnCfg_t;
typedef struct DRV_VIF_StsInfo_s VifFrameInfo_t;
typedef struct DRV_VIF_FramesInfo_s VifFramesInfo_t;
typedef struct DRV_VIF_InputCap_s VifInputCap_t;
typedef struct DRV_VIF_InputCfg_s VifInputCfg_t;
typedef struct DRV_VIF_InputInfo_s VifInputInfo_t;
typedef struct DRV_VIF_OutputCap_s VifOutputCap_t;
typedef struct DRV_VIF_OutputCfg_s VifOutputCfg_t;
typedef struct DRV_VIF_OutputStat_s VifOutputStat_t;
typedef struct DRV_VIF_PatGenCfg_s VifPatGenCfg_t;
typedef struct DRV_VIF_OutputFrameAttr_s VifStaAttr_t;
typedef struct DRV_VIF_WindowInfo_s VifWinInfo_t;

#include "cam_os_wrapper.h"
#include "drv_types.h"
#include "drv_vif_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct DRV_VIF_SensorCfg_s
{
    MI_SYS_FrameScanMode_e eScanMode;
};

typedef struct DRV_VIF_SensorCfg_s DRV_VIF_SensorCfg_t;

struct DRV_VIF_SensorResumeParm_s
{
    MI_U8 u8SnrPad;
    MI_U32 u32DevId;
};

typedef struct DRV_VIF_SensorResumeParm_s DRV_VIF_SensorResumeParm_t;

typedef enum
{
    E_DRV_VIF_RES_INPUT = 0,
    E_DRV_VIF_RES_CHN = 1,
    E_DRV_VIF_RES_OUTPUT = 2,
    E_DRV_VIF_RES_MAX = 3,
} VifResType_e;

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
} VifBufStatus_e;

typedef enum
{
    E_VIF_EVENT_FRAME_START = 0,
    E_VIF_EVENT_FRAME_END = 1,
    E_VIF_EVENT_LINE_COUNT_HIT0 = 2,
    E_VIF_EVENT_LINE_COUNT_HIT1 = 3,
    E_VIF_EVENT_FIFO_FULL = 4,
    E_VIF_EVENT_MAX = 5,
} VifEventType_e;

typedef enum
{
    E_VIF_FRAME_EVENT_WDMA_FRAME_START = 0,
    E_VIF_FRAME_EVENT_WDMA_DONE = 1,
    E_VIF_FRAME_EVENT_WDMA_LINE_CNT = 2,
    E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE = 3,
    E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC = 4,
    E_VIF_FRAME_EVENT_MAX = 5,
} VifFrameEventType_e;

typedef enum
{
    E_VIF_INPUT_INFO_FRAME = 0,
    E_VIF_INPUT_INFO_WORK_STATUS = 1,
    E_VIF_INPUT_INFO_TYPE_MAX = 2,
} VifInputInfoType_e;

typedef enum
{
    E_VIF_CHN_INFO_FRAME = 0,
    E_VIF_CHN_INFO_WORK_STATUS = 1,
    E_VIF_CHN_INFO_TYPE_MAX = 2,
} VifChnInfoType_e;

typedef enum
{
    E_VIF_CHN_DATA_TYPE_PIXEL = 0,
    E_VIF_CHN_DATA_TYPE_AF = 1,
    E_VIF_CHN_DATA_TYPE_GYRO = 2,
    E_VIF_CHN_DATA_TYPE_MAX = 3,
} VifChnDataType_e;

typedef enum
{
    E_VIF_OUTPUT_DATA_TYPE_PIXEL = 0,
    E_VIF_OUTPUT_DATA_TYPE_AF = 1,
    E_VIF_OUTPUT_DATA_TYPE_GYRO = 2,
    E_VIF_OUTPUT_DATA_TYPE_AE_STAT = 3,
    E_VIF_OUTPUT_DATA_TYPE_AWB_STAT = 4,
    E_VIF_OUTPUT_DATA_TYPE_MAX = 5,
} VifOutputDataType_e;

typedef enum
{
    E_DRV_VIF_OUTPUT_TYPE_FRAME_BASE = 0,
    E_DRV_VIF_OUTPUT_TYPE_FRAME_STA = 1,
    E_DRV_VIF_OUTPUT_TYPE_REAL_ISP = 2,
    E_DRV_VIF_OUTPUT_TYPE_REAL_SCL = 3,
    E_DRV_VIF_OUTPUT_TYPE_MAX = 4,
} VifOutputType_e;

typedef enum
{
    E_VIF_INPUT_STATUS_INVAILD = 0,
    E_VIF_INPUT_STATUS_READY = 1,
    E_VIF_INPUT_STATUS_WORKING = 2,
    E_VIF_INPUT_STATUS_MAX = 3,
} VifInputStatus_e;

typedef enum
{
    E_VIF_OUTPUT_STATUS_INVAILD = 0,
    E_VIF_OUTPUT_STATUS_READY = 1,
    E_VIF_OUTPUT_STATUS_WORKING = 2,
    E_VIF_OUTPUT_STATUS_MAX = 3,
} VifOutputStatus_e;

typedef enum
{
    E_NEW_VIF_CRC_OFF = 0,
    E_NEW_VIF_CRC_FRM_LAST = 1,
    E_NEW_VIF_CRC_AFTER_FRM = 2,
    E_NEW_VIF_RGB_ONLY_CAL = 3,
} VifNewCrcMode_e;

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
} VifIntfMode_e;

typedef enum
{
    E_VIF_OUTPUT_INFO_FRAME = 0,
    E_VIF_OUTPUT_INFO_OUTPUT_STATUS = 1,
    E_VIF_OUTPUT_INFO_WORK_STATUS = 2,
} VifOutputInfoType_e;

typedef struct
{
    u8 PipeNum;
    u8 MultiPushAct;
    u8 PipeSel[4];
    u64 Addr[4];
    u8 StaPipeSel[2];
    u64 StaAddr[2];
} __attribute__((packed)) VIF_MultiPush_t;

struct DRV_VIF_BufConf_s
{
    u64 PhyAddr[4];
    u64 PhyAddrAe;
    u64 PhyAddrAf;
    u32 Stride[4];
    u32 StrideAe;
    u32 StrideAf;
    u32 PipeIdTab[4];
    MI_SYS_FieldType_e eFieldType;
    VifCrcMode_e eCrcMode;
    u8 CusFrameId;
    u8 u8SkipFrame;
    VIF_MultiPush_t MultiPushSel __attribute__((aligned(1)));
} __attribute__((packed, aligned(4)));

typedef struct DRV_VIF_BufConf_s VifBufConf_t;

struct DRV_VIF_WindowInfo_s
{
    MI_SYS_PixelFormat_e in_pix_format;
    MI_SYS_PixelFormat_e out_pix_format;
    MI_SYS_DataPrecision_e pixel_width;
    MI_SYS_WindowSize_t in_size;
    MI_SYS_WindowRect_t out_rect;
};

typedef struct DRV_VIF_WindowInfo_s VifWinInfo_t;

struct DRV_VIF_InputCap_s
{
    u32 intf_cap;
    u32 hdr_cap;
};

typedef struct DRV_VIF_InputCap_s VifInputCap_t;

struct DRV_VIF_ChnCap_s
{
    u32 in_pixel_cap;
    u32 out_pixel_cap;
    MI_SYS_WindowSize_t size_cap;
    MI_BOOL bCrop;
    MI_BOOL bFramerate;
    MI_BOOL bPixelShift;
};

typedef struct DRV_VIF_ChnCap_s VifChnCap_t;

struct DRV_VIF_OutputCap_s
{
    VifOutputType_e output_type;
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

typedef struct DRV_VIF_OutputCap_s VifOutputCap_t;

struct DRV_VIF_PatGenCfg_s
{
    u32 nWidth;
    u32 nHeight;
    u32 nFps;
    u32 nFieldModeEnable;
    u8 nChn;
    u8 nEnable;
    u8 nHdrMode;
    u8 nF2ColorIndex;
    MI_SYS_PixelFormat_e eInputFmt;
};

typedef struct DRV_VIF_PatGenCfg_s VifPatGenCfg_t;

struct DRV_VIF_InputCfg_s
{
    VifIntfMode_e intf_mode;
    VifPatGenCfg_t patgen_cfg;
};

typedef struct DRV_VIF_InputCfg_s VifInputCfg_t;

struct DRV_VIF_InputInfo_s
{
};

typedef struct DRV_VIF_InputInfo_s VifInputInfo_t;

struct DRV_VIF_ChnCfg_s
{
    VifChnDataType_e data_type;
    VifWinInfo_t win_info;
    DRV_VIF_FrameRate_e frame_rate;
    u32 fps;
    u32 mask_sel;
    u32 line_cnt;
    u8 sta_set_flag;
    void *pPrivateData;
    void (*OnChnEvent)(u32, VifEventType_e, void *);
};

typedef struct DRV_VIF_ChnCfg_s VifChnCfg_t;

struct DRV_VIF_OutputFrameAttr_s
{
    u32 dev_id;
    u32 bind_type;
    u32 hdr_mode;
    u32 ai_bnr_type;
    u32 ai_hdr_type;
    u32 meta_mask;
};

typedef struct DRV_VIF_OutputFrameAttr_s VifStaAttr_t;

typedef struct
{
    u8 pipe_cnt;
    u8 pipe_tab[5][3];
} DRV_VIF_AiPipeMsg_t;

struct DRV_VIF_OutputCfg_s
{
    VifOutputDataType_e data_type;
    MI_SYS_CompressMode_e compress_mode;
    VifWinInfo_t win;
    MI_BOOL field_en;
    MI_BOOL crop_en;
    VifStaAttr_t sta_attr;
    void *pPrivateData;
    DRV_VIF_AiPipeMsg_t stPipeMsg;
    MI_BOOL cfa_trans_en;
    MI_SYS_BayerId_e cfa_src_format;
    MI_SYS_BayerId_e cfa_dst_format;
    void (*OnEventCallBack)(u32, VifFrameEventType_e, void *);
};

typedef struct DRV_VIF_OutputCfg_s VifOutputCfg_t;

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
    u8 wdmaInactive;
    u8 wdmaValidCnt;
};

typedef struct DRV_VIF_OutputStat_s VifOutputStat_t;

struct DRV_VIF_FrameInfo_s
{
    u64 u64Pts;
    u64 u64MetaData;
    u64 u64DoneBase;
    u64 u64CurrentWrite;
    u64 u64DVAddr;
    u32 finishTime;
    u32 currentTime;
    u32 u32Custom;
    u8 u8ValidCnt;
    u8 u8WdmaInactive;
};

typedef struct DRV_VIF_FrameInfo_s DRV_VIF_FrameInfo_t;

struct DRV_VIF_StsInfo_s
{
    u64 buff_addr;
    u64 pts;
    u8 is_done;
    u8 is_dv;
    u8 is_os;
    u32 customer;
    u32 finish_time;
    u32 misc;
};

typedef struct DRV_VIF_StsInfo_s VifFrameInfo_t;

struct DRV_VIF_FramesInfo_s
{
    u32 buff_cnt;
    u32 cur_time;
    VifFrameInfo_t info[4];
};

typedef struct DRV_VIF_FramesInfo_s VifFramesInfo_t;

typedef enum
{
    E_VIF_AI_BNR_TYPE_NONE = 0,
    E_VIF_AI_BNR_TYPE_LINEAR = 1,
    E_VIF_AI_BNR_TYPE_HDR_FUSION = 2,
    E_VIF_AI_BNR_TYPE_HDR_LONG = 3,
    E_VIF_AI_HDR_TYPE_HDR = 4,
    E_VIF_AI_BNR_TYPE_MAX = 5,
} DRV_VIF_AiBnrAttr_e;

typedef enum
{
    E_SYS_BIND_TYPE_FRAME_BASE = 1,
    E_SYS_BIND_TYPE_SW_LOW_LATENCY = 2,
    E_SYS_BIND_TYPE_REALTIME = 4,
    E_SYS_BIND_TYPE_HW_AUTOSYNC = 8,
    E_SYS_BIND_TYPE_HW_RING = 16,
} DRV_VIF_BindType_e;

typedef enum
{
    E_VIF_DATAPRECISION_8 = 0,
    E_VIF_DATAPRECISION_10 = 1,
    E_VIF_DATAPRECISION_16 = 2,
    E_VIF_DATAPRECISION_12 = 3,
    E_VIF_DATAPRECISION_1T4P_8 = 4,
    E_VIF_DATAPRECISION_1T4P_10 = 5,
    E_VIF_DATAPRECISION_1T4P_16 = 6,
    E_VIF_DATAPRECISION_1T4P_12 = 7,
    E_VIF_DATAPRECISION_1T4P_8_EXT = 8,
    E_VIF_DATAPRECISION_FBC_12 = 10,
    E_VIF_DATAPRECISION_CE = 11,
} VIF_DATAPRECISION;

typedef struct
{
    DRV_VIF_AiBnrAttr_e u8AiType;
    MI_SYS_BindType_e u8BindType;
    u8 u8HdrEn;
} DRV_VIF_AiCfgDesc_t;

typedef struct
{
    DRV_VIF_AiBnrAttr_e u8AiType;
    MI_SYS_BindType_e u8BindType;
    u8 u8HdrEn;
    u8 u8DataPipeId0;
    u8 u8DataPipeId1;
    u8 u8AiPipeId0;
    u8 u8AiPipeId1;
    u8 u8AiPipe0ToWdma;
    u8 u8AiPipe1ToWdma;
    u8 u8P3ToP1En;
    u8 u8P7ToP5En;
    u8 u8Fpn0UseInVif;
    u8 u8Fpn1UseInVif;
    u8 u8AeGetFromVif;
    u8 u8AfGetFromVif;
    u8 u8AwbGetFromVif;
    u8 u8UsedFlag;
} DRV_VIF_AiPathCfg_t;

typedef struct
{
    MI_BOOL sta_update_flag;
    u32 sta_crc32_val;
} DRV_VIF_StaCrcCheck_t;

typedef struct
{
    u16 grp_id;
    u16 bind_mode;
    u16 scl_en;
    u16 hdr_type;
    u16 ai_bnr_type;
    u16 ai_hdr_en;
    u32 sta_mask;
    u8 enable_virt;
} DRV_VIF_AiPipeParam_t;

typedef enum
{
    E_DRV_VIF_STATUS_ON = 0,
    E_DRV_VIF_STATUS_OFF = 1,
    E_DRV_VIF_STATUS_SUSPEND = 2,
    E_DRV_VIF_STATUS_RESUME = 3,
    E_DRV_VIF_MAX = 4,
} VifPMStatus_e;

#endif
