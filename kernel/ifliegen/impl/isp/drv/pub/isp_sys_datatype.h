#ifndef _ISP_SYS_DATATYPE_H_
#define _ISP_SYS_DATATYPE_H_

typedef struct ISP_CmdqIf_t ISP_CmdqIf_t;

#include "cam_os_wrapper.h"
#include "isp_sys_common.h"

typedef enum
{
    E_ISP_DATA_PRECISION_8BPP = 0,
    E_ISP_DATA_PRECISION_10BPP = 1,
    E_ISP_DATA_PRECISION_12BPP = 2,
    E_ISP_DATA_PRECISION_14BPP = 3,
    E_ISP_DATA_PRECISION_16BPP = 4,
    E_ISP_DATA_PRECISION_MAX = 5,
} ISP_DataPrecision_e;

typedef enum
{
    E_ISP_PIXEL_BAYERID_RG = 0,
    E_ISP_PIXEL_BAYERID_GR = 1,
    E_ISP_PIXEL_BAYERID_BG = 2,
    E_ISP_PIXEL_BAYERID_GB = 3,
    E_ISP_PIXEL_RGBIR_R0 = 4,
    E_ISP_PIXEL_RGBIR_G0 = 5,
    E_ISP_PIXEL_RGBIR_B0 = 6,
    E_ISP_PIXEL_RGBIR_G1 = 7,
    E_ISP_PIXEL_RGBIR_G2 = 8,
    E_ISP_PIXEL_RGBIR_I0 = 9,
    E_ISP_PIXEL_RGBIR_G3 = 10,
    E_ISP_PIXEL_RGBIR_I1 = 11,
    E_ISP_PIXEL_BAYERID_MAX = 12,
} ISP_BayerId_e;

typedef enum
{
    E_ISP_PIXEL_FRAME_YUV422_YUYV = 0,
    E_ISP_PIXEL_FRAME_ARGB8888 = 1,
    E_ISP_PIXEL_FRAME_ABGR8888 = 2,
    E_ISP_PIXEL_FRAME_BGRA8888 = 3,
    E_ISP_PIXEL_FRAME_RGB565 = 4,
    E_ISP_PIXEL_FRAME_ARGB1555 = 5,
    E_ISP_PIXEL_FRAME_ARGB4444 = 6,
    E_ISP_PIXEL_FRAME_I2 = 7,
    E_ISP_PIXEL_FRAME_I4 = 8,
    E_ISP_PIXEL_FRAME_I8 = 9,
    E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 10,
    E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
    E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 = 12,
    E_ISP_PIXEL_FRAME_YUV_TILE_420 = 13,
    E_ISP_PIXEL_FRAME_YUV422_UYVY = 14,
    E_ISP_PIXEL_FRAME_YUV422_YVYU = 15,
    E_ISP_PIXEL_FRAME_YUV422_VYUY = 16,
    E_ISP_PIXEL_FRAME_YUV422_PLANAR = 17,
    E_ISP_PIXEL_FRAME_YUV420_PLANAR = 18,
    E_ISP_PIXEL_FRAME_FBC_420 = 19,
    E_ISP_PIXEL_FRAME_RGB_BAYER_BASE = 20,
    E_ISP_PIXEL_FRAME_RGB_BAYER_NUM = 79,
    E_ISP_PIXEL_FRAME_RGB888 = 80,
    E_ISP_PIXEL_FRAME_BGR888 = 81,
    E_ISP_PIXEL_FRAME_GRAY8 = 82,
    E_ISP_PIXEL_FRAME_RGB101010 = 83,
    E_ISP_PIXEL_FRAME_RGB888_PLANAR = 84,
    E_ISP_PIXEL_FRAME_FORMAT_MAX = 85,
} ISP_PixelFormat_e;

typedef enum
{
    E_ISP_COMPRESS_MODE_NONE = 0,
    E_ISP_COMPRESS_MODE_SEG = 1,
    E_ISP_COMPRESS_MODE_LINE = 2,
    E_ISP_COMPRESS_MODE_FRAME = 3,
    E_ISP_COMPRESS_MODE_TO_8BIT = 4,
    E_ISP_COMPRESS_MODE_TO_6BIT = 5,
    E_ISP_COMPRESS_MODE_IFC = 6,
    E_ISP_COMPRESS_MODE_SFBC0 = 7,
    E_ISP_COMPRESS_MODE_SFBC1 = 8,
    E_ISP_COMPRESS_MODE_SFBC2 = 9,
    E_ISP_COMPRESS_MODE_BUTT = 10,
} ISP_CompressMode_e;

typedef struct
{
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} ISP_WindowRect_t;

typedef enum
{
    E_ISP_HDR_TYPE_OFF = 0,
    E_ISP_HDR_TYPE_VC = 1,
    E_ISP_HDR_TYPE_DOL = 2,
    E_ISP_HDR_TYPE_COMP = 4,
    E_ISP_HDR_TYPE_LI = 8,
    E_ISP_HDR_TYPE_COMPVS = 16,
    E_ISP_HDR_TYPE_DCG = 32,
    E_ISP_HDR_TYPE_MAX = 33,
} ISP_HDRType_e;

typedef enum
{
    E_ISP_HDR_FUSION_TYPE_NONE = 0,
    E_ISP_HDR_FUSION_TYPE_2TO1 = 1,
    E_ISP_HDR_FUSION_TYPE_3TO1 = 2,
    E_ISP_HDR_FUSION_TYPE_MAX = 3,
} ISP_HDRFusionType_e;

typedef enum
{
    E_ISP_WAIT_NODE_NONE = 0,
    E_ISP_WAIT_NODE_ISPOUT = 1,
    E_ISP_WAIT_NODE_IR = 2,
} ISP_WaitDoneNode_e;

typedef enum
{
    E_ISP_IRQ_STATUS_NONE = 0,
    E_ISP_IRQ_STATUS_FRAMEDONE = 1,
    E_ISP_IRQ_STATUS_FRAMEDROP = 2,
    E_ISP_IRQ_STATUS_VSYNC = 4,
    E_ISP_IRQ_STATUS_CRC_FAIL = 16,
    E_ISP_IRQ_STATUS_RDMAVFC_FAIL = 32,
    E_ISP_IRQ_STATUS_3DNRVFC_FAIL = 64,
    E_ISP_IRQ_STATUS_FIFOFULL = 128,
    E_ISP_IRQ_STATUS_SKIP_FRAME = 256,
    E_ISP_IRQ_STATUS_WAIT_FRAME = 512,
    E_ISP_IRQ_STATUS_OVERFLOW = 1024,
    E_ISP_IRQ_STATUS_BE_FRAMEDONE = 2048,
} ISP_IrqStatus_e;

typedef enum
{
    E_ISP_OUT_WDMA_TYPE_NORMAL = 0,
    E_ISP_OUT_WDMA_TYPE_AUTOSYNC = 1,
} ISP_OutWdmaType_e;

typedef enum
{
    E_ISP_IRQ_MODE_WDMA420 = 1,
} ISP_IrqMode_e;

typedef enum
{
    E_ISP_INPUT_MODE_INVALID = 0,
    E_ISP_INPUT_MODE_FRAMEBUF_RAW_MODE = 1,
    E_ISP_INPUT_MODE_FRAMEBUF_YUV_MODE = 2,
    E_ISP_INPUT_MODE_REALTIME_RAW_MODE = 3,
    E_ISP_INPUT_MODE_REALTIME_YUV_MODE = 4,
    E_ISP_INPUT_MODE_MAX = 5,
} ISP_InputMode_e;

typedef enum
{
    E_ISP_CRC_MODE_OFF = 0,
    E_ISP_CRC_MODE_INSIDE = 1,
    E_ISP_CRC_MODE_OUTSIDE = 2,
    E_ISP_CRC_MODE_REG_CAL = 3,
    E_ISP_CRC_MODE_MAX = 4,
} ISP_CrcMode_e;

typedef enum
{
    E_ISP_ROT_TYPE_OFF = 0,
    E_ISP_ROT_TYPE_90 = 1,
    E_ISP_ROT_TYPE_180 = 2,
    E_ISP_ROT_TYPE_270 = 3,
    E_ISP_ROT_TYPE_MIRROR = 4,
    E_ISP_ROT_TYPE_FLIP = 5,
    E_ISP_ROT_TYPE_90_MIRROR = 6,
    E_ISP_ROT_TYPE_270_MIRROR = 7,
    E_ISP_ROT_TYPE_MAX = 8,
} ISP_RotType_e;

typedef enum
{
    E_ISP_AI_TYPE_AIBNR = 0,
    E_ISP_AI_TYPE_AIWDR = 1,
    E_ISP_AI_TYPE_MAX = 2,
} ISP_AiType_e;

typedef enum
{
    E_ISP_AI_BNR_SOURCE_TYPE_NONE = 0,
    E_ISP_AI_BNR_SOURCE_TYPE_LINEAR = 1,
    E_ISP_AI_BNR_SOURCE_TYPE_HDR_FUSION = 2,
    E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG = 3,
    E_ISP_AI_BNR_SOURCE_TYPE_MAX = 4,
} ISP_AiBnrSourceType_e;

typedef enum
{
    E_ISP_AI_BNR_BUF_METHOD_NONE = 0,
    E_ISP_AI_BNR_BUF_METHOD_1 = 1,
    E_ISP_AI_BNR_BUF_METHOD_2 = 2,
    E_ISP_AI_BNR_BUF_METHOD_3 = 3,
    E_ISP_AI_BNR_BUF_METHOD_MAX = 4,
} ISP_AiBnrBufferMethod_e;

typedef enum
{
    E_ISP_AI_BNR_RUN_MODE_NONE = 0,
    E_ISP_AI_BNR_RUN_MODE_LEGACY = 1,
    E_ISP_AI_BNR_RUN_MODE_BYPASS = 2,
    E_ISP_AI_BNR_RUN_MODE_RING = 3,
    E_ISP_AI_BNR_RUN_MODE_MAX = 4,
} ISP_AiBnrRunMode_e;

typedef enum
{
    E_ISP_STA_REWIND_PATH_NONE = 0,
    E_ISP_STA_REWIND_PATH_DPC = 1,
    E_ISP_STA_REWIND_PATH_RDMA = 2,
    E_ISP_STA_REWIND_PATH_MAX = 3,
} ISP_StaRewindPath_e;

typedef enum
{
    E_ISP_SHARED_STA_MODULE_NONE = 0,
    E_ISP_SHARED_STA_MODULE_AE = 1,
    E_ISP_SHARED_STA_MODULE_AWB = 2,
    E_ISP_SHARED_STA_MODULE_AF = 3,
    E_ISP_SHARED_STA_MODULE_FPN0 = 4,
    E_ISP_SHARED_STA_MODULE_FPN1 = 5,
    E_ISP_SHARED_STA_MODULE_MAX = 6,
} ISP_SharedStaModule_e;

typedef enum
{
    E_ISP_CTRLPARAM_FORMAT_U8 = 0,
    E_ISP_CTRLPARAM_FORMAT_NV12 = 1,
    E_ISP_CTRLPARAM_FORMAT_INT16 = 2,
    E_ISP_CTRLPARAM_FORMAT_INT32 = 3,
    E_ISP_CTRLPARAM_FORMAT_INT8 = 4,
    E_ISP_CTRLPARAM_FORMAT_FP32 = 5,
    E_ISP_CTRLPARAM_FORMAT_UNKNOWN = 6,
    E_ISP_CTRLPARAM_FORMAT_ARGB8888 = 7,
    E_ISP_CTRLPARAM_FORMAT_ABGR8888 = 8,
    E_ISP_CTRLPARAM_FORMAT_GRAY = 9,
    E_ISP_CTRLPARAM_FORMAT_COMPLEX64 = 10,
} ISP_CtrlParamElementFormat_e;

typedef struct
{
    u32 alignBufSize;
} ISP_AiTensorDesc_t;

typedef struct
{
    u8 inCount;
    u8 outCount;
    s32 isSharedBuf;
    ISP_CtrlParamElementFormat_e eCtrlParamFormat;
    u32 ctrlParamNum;
    ISP_AiTensorDesc_t desc[30];
} ISP_AiInOutDesc_t;

typedef enum
{
    E_ISP_AI_MODEL_TYPE_NONE = 0,
    E_ISP_AI_MODEL_TYPE_ESVD = 1,
    E_ISP_AI_MODEL_TYPE_ESVD_HDR_FUSION = 2,
    E_ISP_AI_MODEL_TYPE_UNETX9 = 3,
    E_ISP_AI_MODEL_TYPE_TINYUNET = 4,
    E_ISP_AI_MODEL_TYPE_2DNR = 5,
    E_ISP_AI_MODEL_TYPE_UNETX9_HDR_FUSION = 6,
    E_ISP_AI_MODEL_TYPE_UNET2 = 7,
    E_ISP_AI_MODEL_TYPE_GENERAL = 255,
    E_ISP_AI_MODEL_TYPE_MAX = 256,
} ISP_AiModelType_e;

typedef enum
{
    E_ISP_AI_PRE_TYPE_NO = 0,
    E_ISP_AI_PRE_TYPE_FUSED = 1,
    E_ISP_AI_PRE_TYPE_DENOISE = 2,
    E_ISP_AI_PRE_TYPE_IIR_OUTPUT = 3,
    E_ISP_AI_PRE_TYPE_MAX = 4,
} ISP_AiPreType_e;

typedef struct
{
    u32 aiIspType;
    u32 aiIspTrainingMethod;
    u32 isRingMode;
} ISP_AiChnDesc_t;

typedef struct
{
    u32 ipuChnId;
    ISP_AiInOutDesc_t inOutDesc;
    ISP_AiChnDesc_t chnDesc;
    u32 aiBnrOB;
} ISP_AiDesc_t;

typedef struct
{
    bool aibnrEn;
    int width;
    int height;
    int fps;
    int extraLine[3];
    int maxLineSize[3];
    int maxBufSize[3];
} ISP_AiUserConfig_t;

typedef struct
{
    bool aiBnrNeedUpdate;
    bool aiWdrNeedUpdate;
    bool aiBnrRing;
    ISP_AiBnrSourceType_e aiBnrType;
    ISP_AiBnrBufferMethod_e aiBnrBufMethod;
    ISP_AiDesc_t aiBnrDesc;
    u32 aiWdrType;
    ISP_AiDesc_t aiWdrDesc;
    ISP_AiUserConfig_t aiUserCfg;
    u32 modelId;
} ISP_AiConfig_t;

typedef struct
{
    s32 (*alloc)(u32, u8 *, u32, u64 *);
    s32 (*free)(u32, u64);
    void *(*map)(u64, u32, u8);
    void (*unmap)(void *);
    s32 (*flush_cache)(void *, u32);
    s32 (*sys_memcpypa)(u64, u64, u32);
} ISP_MemAllocator_t;

typedef struct
{
    u32 bindId;
    u32 vifChnId;
    u32 snrFlag;
} ISP_SensorConfig_t;

typedef struct
{
    bool needUpdate;
    ISP_HDRType_e type;
    ISP_HDRFusionType_e fusion;
    u32 exposureMask;
    s32 ringBufRatio;
} ISP_HdrConfig_t;

typedef struct
{
    bool needUpdate;
    u32 level;
    u32 bnRatio;
} ISP_DnrConfig_t;

typedef struct
{
    bool needUpdate;
    ISP_RotType_e type;
    s32 extraBuffer;
} ISP_RotConfig_t;

typedef struct
{
    u32 centerXOffset;
    u32 centerYOffset;
    u32 alpha;
    u32 beta;
    u32 cropLeft;
    u32 cropRight;
} ISP_LdcAttr_t;

typedef struct
{
    bool needUpdate;
    bool bLdcEnable;
    ISP_LdcAttr_t ldcAttr;
} ISP_LdcConfig_t;

typedef struct
{
    bool needUpdate;
    bool bY2bEnable;
} ISP_Y2bConfig_t;

typedef struct
{
    ISP_PixelFormat_e format;
    ISP_DataPrecision_e precision;
    ISP_CompressMode_e compressMode;
    ISP_WindowRect_t rect;
    ISP_CrcMode_e crcMode;
    bool vifStaEn;
    u32 overlap;
} ISP_InConfig_t;

typedef struct
{
    u32 stride[3];
    u64 phyAddr[3];
    u16 buffHeight;
    ISP_WindowRect_t rect;
    u64 metaInfo;
} ISP_InBufConfig_t;

typedef struct
{
    bool portEnable;
    bool cropEnable;
    ISP_PixelFormat_e format;
    ISP_DataPrecision_e precision;
    ISP_CompressMode_e compressMode;
    ISP_WindowRect_t rectCrop;
    ISP_CrcMode_e crcMode;
    u32 stride[3];
    u64 phyAddr[3];
    u64 metaInfo;
    u32 frameIdx;
    ISP_OutWdmaType_e wdmaType;
    bool motOutputEn;
    ss_miu_addr_t motPhyAddr;
} ISP_OutConfig_t;

typedef struct
{
    u8 aeMetaIndex;
    u8 histoMetaIndex;
    u8 awbMetaIndex;
    u8 afMetaIndex;
    u8 staModeMask;
    u64 *pPhyMetaDataAddr;
    u32 *pMetaDataSize;
} ISP_VifStaConfig_t;

typedef struct
{
    ISP_VifStaConfig_t vifStaCfg;
} ISP_StaConfig_t;

typedef struct
{
    bool (*check_hdr)(ISP_HDRType_e, ISP_HDRFusionType_e, u16);
    bool (*check_rot)(ISP_RotType_e);
    bool (*check_input_yuv_format)(ISP_PixelFormat_e);
    bool (*check_input_bayer_format)(ISP_PixelFormat_e);
    bool (*check_output_format)(ISP_PixelFormat_e);
    bool (*check_input_compress)(ISP_CompressMode_e);
    bool (*check_output_compress)(ISP_CompressMode_e);
    bool (*check_ai)(ISP_AiType_e);
} ISP_HwCapabilityOps_t;

typedef struct
{
    bool rdmaCap;
    bool hdrCap;
    bool rotCap;
    bool flipCap;
    bool mirrCap;
    bool ldcCap;
    bool y2bCap;
    u8 dnrMaxLevel;
    u8 outPortCap;
    u32 inMinWidth;
    u32 inMaxWidth;
    u32 inMinHeight;
    u32 inMaxHeight;
    u32 inRotMaxHeight;
    u32 inYuvMinWidth;
    u32 inYuvMinHeight;
    u32 outMinWidth;
    u32 outMaxWidth;
    u32 outMinHeight;
    u32 outMaxHeight;
    ISP_HwCapabilityOps_t ops;
} ISP_HwCapability_t;

typedef struct
{
    bool needUpdate;
    u32 groupId;
    ISP_InputMode_e inputMode;
    ISP_WaitDoneNode_e waitNode;
    ISP_SensorConfig_t snrCfg;
    ISP_HdrConfig_t hdrCfg;
    ISP_DnrConfig_t dnrCfg;
    ISP_RotConfig_t rotCfg;
    ISP_InConfig_t inCfg;
    ISP_InBufConfig_t inBufCfg;
    ISP_OutConfig_t outCfg[4];
    ISP_AiConfig_t aiCfg;
    ISP_StaConfig_t staCfg;
    ISP_LdcConfig_t ldcCfg;
    ISP_Y2bConfig_t y2bCfg;
    u32 sequenceNum;
} ISP_ChnConfig_t;

struct ISP_CmdqIf_t
{
    int (*RegW)(u32, struct ISP_CmdqIf_t *, u32, u16);
    int (*RegWM)(u32, struct ISP_CmdqIf_t *, u32, u16, u16);
    int (*RegWMaskMulti)(u32, struct ISP_CmdqIf_t *, void *, u16);
    int (*RegPollWait)(u32, struct ISP_CmdqIf_t *, u32, u16, u16, u32);
    int (*CmdDelay)(u32, struct ISP_CmdqIf_t *, u32);
};

typedef struct ISP_CmdqIf_t ISP_CmdqIf_t;

typedef struct
{
    int (*IspApiSet)(u32, u32, u32, void *);
    int (*IspApiGet)(u32, u32, u32, void *);
} ISP_ApiFilter_t;

typedef struct
{
    u32 u32InputTensorCount;
    u32 u32OutputTensorCount;
    u64 au64PhyAddr[60];
} ISP_AiTensorAddr_t;

typedef struct
{
    u32 isoGain;
    u32 snrShutter;
    u32 snrGain;
    u32 ispGain;
    u32 curFps;
    u32 histDelayIndex;
    u32 reserved;
} ISP_ModParaInfoCus3aParam_t;

#endif
