#ifndef _CHIP_COMMON_DISP_HAL_PUB_HAL_DISP_ST_H_
#define _CHIP_COMMON_DISP_HAL_PUB_HAL_DISP_ST_H_


typedef enum
{
    E_HAL_DISP_QUERY_RET_OK = 0,
    E_HAL_DISP_QUERY_RET_CFGERR = 1,
    E_HAL_DISP_QUERY_RET_NOTSUPPORT = 2,
    E_HAL_DISP_QUERY_RET_NONEED = 3,
    E_HAL_DISP_QUERY_RET_IMPLICIT_ERR = 4,
} HalDispQueryRet_e;

typedef enum
{
    E_HAL_DISP_QUERY_DEVICE_INIT = 0,
    E_HAL_DISP_QUERY_DEVICE_DEINIT = 1,
    E_HAL_DISP_QUERY_DEVICE_ENABLE = 2,
    E_HAL_DISP_QUERY_DEVICE_ATTACH = 3,
    E_HAL_DISP_QUERY_DEVICE_DETACH = 4,
    E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR = 5,
    E_HAL_DISP_QUERY_DEVICE_INTERFACE = 6,
    E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING = 7,
    E_HAL_DISP_QUERY_DEVICE_VGA_PARAM = 8,
    E_HAL_DISP_QUERY_DEVICE_COLORTEMP = 9,
    E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM = 10,
    E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM = 11,
    E_HAL_DISP_QUERY_DEVICE_LCD_PARAM = 12,
    E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM = 13,
    E_HAL_DISP_QUERY_DEVICE_TIME_ZONE = 14,
    E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO = 15,
    E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG = 16,
    E_HAL_DISP_QUERY_VIDEOLAYER_INIT = 17,
    E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE = 18,
    E_HAL_DISP_QUERY_VIDEOLAYER_BIND = 19,
    E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND = 20,
    E_HAL_DISP_QUERY_VIDEOLAYER_ATTR = 21,
    E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS = 22,
    E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY = 23,
    E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE = 24,
    E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE = 25,
    E_HAL_DISP_QUERY_INPUTPORT_INIT = 26,
    E_HAL_DISP_QUERY_INPUTPORT_ENABLE = 27,
    E_HAL_DISP_QUERY_INPUTPORT_ATTR = 28,
    E_HAL_DISP_QUERY_INPUTPORT_SHOW = 29,
    E_HAL_DISP_QUERY_INPUTPORT_HIDE = 30,
    E_HAL_DISP_QUERY_INPUTPORT_BEGIN = 31,
    E_HAL_DISP_QUERY_INPUTPORT_END = 32,
    E_HAL_DISP_QUERY_INPUTPORT_FLIP = 33,
    E_HAL_DISP_QUERY_INPUTPORT_ROTATE = 34,
    E_HAL_DISP_QUERY_INPUTPORT_CROP = 35,
    E_HAL_DISP_QUERY_INPUTPORT_RING_BUFF_ATTR = 36,
    E_HAL_DISP_QUERY_INPUTPORT_IMIADDR = 37,
    E_HAL_DISP_QUERY_CLK_SET = 38,
    E_HAL_DISP_QUERY_CLK_GET = 39,
    E_HAL_DISP_QUERY_PQ_SET = 40,
    E_HAL_DISP_QUERY_PQ_GET = 41,
    E_HAL_DISP_QUERY_DRVTURNING_SET = 42,
    E_HAL_DISP_QUERY_DRVTURNING_GET = 43,
    E_HAL_DISP_QUERY_DBGMG_GET = 44,
    E_HAL_DISP_QUERY_REG_ACCESS = 45,
    E_HAL_DISP_QUERY_REG_FLIP = 46,
    E_HAL_DISP_QUERY_REG_WAITDONE = 47,
    E_HAL_DISP_QUERY_DMA_INIT = 48,
    E_HAL_DISP_QUERY_DMA_DEINIT = 49,
    E_HAL_DISP_QUERY_DMA_BIND = 50,
    E_HAL_DISP_QUERY_DMA_UNBIND = 51,
    E_HAL_DISP_QUERY_DMA_ATTR = 52,
    E_HAL_DISP_QUERY_DMA_BUFFERATTR = 53,
    E_HAL_DISP_QUERY_HW_INFO = 54,
    E_HAL_DISP_QUERY_CLK_INIT = 55,
    E_HAL_DISP_QUERY_CMDQINF = 56,
    E_HAL_DISP_QUERY_INTERCFG_SET = 57,
    E_HAL_DISP_QUERY_INTERCFG_GET = 58,
    E_HAL_DISP_QUERY_DEVICE_VGA_PARAM_GET = 59,
    E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM_GET = 60,
    E_HAL_DISP_QUERY_DEVICE_LCD_PARAM_GET = 61,
    E_HAL_DISP_QUERY_MAX = 62,
} HalDispQueryType_e;

typedef enum
{
    E_HAL_DISP_OUTPUT_PAL = 0,
    E_HAL_DISP_OUTPUT_NTSC = 1,
    E_HAL_DISP_OUTPUT_960H_PAL = 2,
    E_HAL_DISP_OUTPUT_960H_NTSC = 3,
    E_HAL_DISP_OUTPUT_1080P24 = 4,
    E_HAL_DISP_OUTPUT_1080P25 = 5,
    E_HAL_DISP_OUTPUT_1080P30 = 6,
    E_HAL_DISP_OUTPUT_720P50 = 7,
    E_HAL_DISP_OUTPUT_720P60 = 8,
    E_HAL_DISP_OUTPUT_1080I50 = 9,
    E_HAL_DISP_OUTPUT_1080I60 = 10,
    E_HAL_DISP_OUTPUT_1080P50 = 11,
    E_HAL_DISP_OUTPUT_1080P60 = 12,
    E_HAL_DISP_OUTPUT_576P50 = 13,
    E_HAL_DISP_OUTPUT_480P60 = 14,
    E_HAL_DISP_OUTPUT_640x480_60 = 15,
    E_HAL_DISP_OUTPUT_800x600_60 = 16,
    E_HAL_DISP_OUTPUT_1024x768_60 = 17,
    E_HAL_DISP_OUTPUT_1280x1024_60 = 18,
    E_HAL_DISP_OUTPUT_1366x768_60 = 19,
    E_HAL_DISP_OUTPUT_1440x900_60 = 20,
    E_HAL_DISP_OUTPUT_1280x800_60 = 21,
    E_HAL_DISP_OUTPUT_1680x1050_60 = 22,
    E_HAL_DISP_OUTPUT_1920x2160_30 = 23,
    E_HAL_DISP_OUTPUT_1600x1200_60 = 24,
    E_HAL_DISP_OUTPUT_1920x1200_60 = 25,
    E_HAL_DISP_OUTPUT_2560x1440_30 = 26,
    E_HAL_DISP_OUTPUT_2560x1600_60 = 27,
    E_HAL_DISP_OUTPUT_3840x2160_30 = 28,
    E_HAL_DISP_OUTPUT_3840x2160_60 = 29,
    E_HAL_DISP_OUTPUT_USER = 30,
    E_HAL_DISP_OUTPUT_MAX = 31,
} HalDispDeviceTiming_e;

typedef enum
{
    E_HAL_DISP_CSC_MATRIX_BYPASS = 0,
    E_HAL_DISP_CSC_MATRIX_BT601_TO_BT709 = 1,
    E_HAL_DISP_CSC_MATRIX_BT709_TO_BT601 = 2,
    E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC = 3,
    E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC = 4,
    E_HAL_DISP_CSC_MATRIX_RGB_TO_BT601_PC = 5,
    E_HAL_DISP_CSC_MATRIX_RGB_TO_BT709_PC = 6,
    E_HAL_DISP_CSC_MATRIX_MAX = 7,
} HalDispCscmatrix_e;

typedef enum
{
    E_HAL_DISP_PIXEL_FRAME_YUV422_YUYV = 0,
    E_HAL_DISP_PIXEL_FRAME_ARGB8888 = 1,
    E_HAL_DISP_PIXEL_FRAME_ABGR8888 = 2,
    E_HAL_DISP_PIXEL_FRAME_BGRA8888 = 3,
    E_HAL_DISP_PIXEL_FRAME_RGB565 = 4,
    E_HAL_DISP_PIXEL_FRAME_ARGB1555 = 5,
    E_HAL_DISP_PIXEL_FRAME_ARGB4444 = 6,
    E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 7,
    E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 8,
    E_HAL_DISP_PIXEL_FRAME_YUV_MST_420 = 9,
    E_HAL_DISP_PIXEL_FRAME_FORMAT_MAX = 10,
} HalDispPixelFormat_e;

typedef enum
{
    E_HAL_DISP_COMPRESS_MODE_NONE = 0,
    E_HAL_DISP_COMPRESS_MODE_SEG = 1,
    E_HAL_DISP_COMPRESS_MODE_LINE = 2,
    E_HAL_DISP_COMPRESS_MODE_FRAME = 3,
    E_HAL_DISP_COMPRESS_MODE_MAX = 4,
} HalDispPixelCompressMode_e;

typedef enum
{
    E_HAL_DISP_TILE_MODE_NONE = 0,
    E_HAL_DISP_TILE_MODE_16x16 = 1,
    E_HAL_DISP_TILE_MODE_16x32 = 2,
    E_HAL_DISP_TILE_MODE_32x16 = 3,
    E_HAL_DISP_TILE_MODE_32x32 = 4,
} HalDispTileMode_e;

typedef enum
{
    E_HAL_DISP_ROTATE_NONE = 0,
    E_HAL_DISP_ROTATE_90 = 1,
    E_HAL_DISP_ROTATE_180 = 2,
    E_HAL_DISP_ROTATE_270 = 3,
    E_HAL_DISP_ROTATE_NUM = 4,
} HalDispRotateMode_e;

typedef enum
{
    E_HAL_DISP_TIMEZONE_NONE = 0,
    E_HAL_DISP_TIMEZONE_SYNC = 1,
    E_HAL_DISP_TIMEZONE_BACKPORCH = 2,
    E_HAL_DISP_TIMEZONE_ACTIVE = 3,
    E_HAL_DISP_TIMEZONE_FRONTPORCH = 4,
    E_HAL_DISP_TIMEZONE_NUM = 5,
} HalDispTimeZoneType_e;

typedef enum
{
    E_HAL_DISP_DRV_TURNING_RGB = 0,
    E_HAL_DISP_DRV_TRUNING_NUM = 1,
} HalDispDrvTruningType_e;

typedef enum
{
    E_HAL_DISP_REG_ACCESS_CPU = 0,
    E_HAL_DISP_REG_ACCESS_CMDQ = 1,
    E_HAL_DISP_REG_ACCESS_NUM = 2,
} HalDispRegAccessType_e;

typedef enum
{
    E_HAL_DISP_DMA_INPUT_DEVICE_FRONT = 0,
    E_HAL_DISP_DMA_INPUT_DEVICE_BACK = 1,
    E_HAL_DISP_DMA_INPUT_NUM = 2,
} HalDispDmaInputType_e;

typedef enum
{
    E_HAL_DISP_DMA_ACCESS_TYPE_IMI = 0,
    E_HAL_DISP_DMA_ACCESS_TYPE_EMI = 1,
    E_HAL_DISP_DMA_ACCESS_TYPE_NUM = 2,
} HalDispDmaAccessType_e;

typedef enum
{
    E_HAL_DISP_DMA_OUTPUT_MODE_FRAME = 0,
    E_HAL_DISP_DMA_OUTPUT_MODE_RING = 1,
    E_HAL_DISP_DMA_OUTPUT_MODE_NUM = 2,
} HalDispDmaOutputMode_e;

typedef enum
{
    E_HAL_DISP_DMA_PIX_FMT_YUV422 = 0,
    E_HAL_DISP_DMA_PIX_FMT_YUV420 = 1,
    E_HAL_DISP_DMA_PIX_FMT_YCSep422 = 2,
    E_HAL_DISP_DMA_PIX_FMT_YUVSep422 = 3,
    E_HAL_DISP_DMA_PIX_FMT_YUVSep420 = 4,
    E_HAL_DISP_DMA_PIX_FMT_ARGB = 5,
    E_HAL_DISP_DMA_PIX_FMT_ABGR = 6,
    E_HAL_DISP_DMA_PIX_FMT_RGBA = 7,
    E_HAL_DISP_DMA_PIX_FMT_BGRA = 8,
    E_HAL_DISP_DMA_PIX_FMT_NUM = 9,
} HalDispDmaPixelFormat_e;

typedef enum
{
    E_HAL_DISP_HW_INFO_DEVICE = 0,
    E_HAL_DISP_HW_INFO_VIDEOLAYER = 1,
    E_HAL_DISP_HW_INFO_INPUTPORT = 2,
    E_HAL_DISP_HW_INFO_NUM = 3,
} HalDispHwInfoType_e;

typedef enum
{
    E_HAL_DISP_INTER_CFG_NONE = 0,
    E_HAL_DISP_INTER_CFG_BOOTLOGO = 1,
    E_HAL_DISP_INTER_CFG_COLORID = 2,
    E_HAL_DISP_INTER_CFG_GOPBLENDID = 4,
} HalDispInternalConfigType_e;

typedef struct
{
    HalDispQueryType_e enQueryType;
    void *pInCfg;
    long unsigned int u32CfgSize;
} HalDispQueryInConfig_t;

typedef struct
{
    HalDispQueryRet_e enQueryRet;
    void (*pSetFunc)(void *, void *);
} HalDispQueryOutConfig_t;

typedef struct
{
    HalDispQueryInConfig_t stInCfg;
    HalDispQueryOutConfig_t stOutCfg;
} HalDispQueryConfig_t;

typedef struct
{
    short unsigned int u16HsyncWidth;
    short unsigned int u16HsyncBackPorch;
    short unsigned int u16Hstart;
    short unsigned int u16Hactive;
    short unsigned int u16Htotal;
    short unsigned int u16VsyncWidth;
    short unsigned int u16VsyncBackPorch;
    short unsigned int u16Vstart;
    short unsigned int u16Vactive;
    short unsigned int u16Vtotal;
    short unsigned int u16Fps;
    short unsigned int u16SscStep;
    short unsigned int u16SscSpan;
    long unsigned int u32VSyncPeriod;
    long unsigned int u32VBackPorchPeriod;
    long unsigned int u32VActivePeriod;
    long unsigned int u32VFrontPorchPeriod;
} HalDispDeviceTimingConfig_t;

typedef struct
{
    HalDispDeviceTiming_e eTimeType;
    HalDispDeviceTimingConfig_t stDeviceTimingCfg;
} HalDispDeviceTimingInfo_t;

typedef struct
{
    HalDispCscmatrix_e eCscMatrix;
    long unsigned int u32Luma;
    long unsigned int u32Contrast;
    long unsigned int u32Hue;
    long unsigned int u32Saturation;
} HalDispCsc_t;

typedef struct
{
    HalDispCsc_t stCsc;
    long unsigned int u32Gain;
    long unsigned int u32Sharpness;
} HalDispVgaParam_t;

typedef struct
{
    HalDispCsc_t stCsc;
    long unsigned int u32Sharpness;
} HalDispHdmiParam_t;

typedef struct
{
    unsigned char bEnable;
} HalDispCvbsParam_t;

typedef struct
{
    HalDispCsc_t stCsc;
    long unsigned int u32Sharpness;
} HalDispLcdParam_t;

typedef struct
{
    unsigned char bEn;
    short unsigned int u16EntryNum;
    unsigned char *pu8ColorR;
    unsigned char *pu8ColorG;
    unsigned char *pu8ColorB;
} HalDispGammaParam_t;

typedef struct
{
    short unsigned int u16RedOffset;
    short unsigned int u16GreenOffset;
    short unsigned int u16BlueOffset;
    short unsigned int u16RedColor;
    short unsigned int u16GreenColor;
    short unsigned int u16BlueColor;
} HalDispColorTemp_t;

typedef struct
{
    short unsigned int u16X;
    short unsigned int u16Y;
    short unsigned int u16Width;
    short unsigned int u16Height;
} HalDispVidWinRect_t;

typedef struct
{
    long unsigned int u32Width;
    long unsigned int u32Height;
} HalDispVideoLyaerSize_t;

typedef struct
{
    HalDispVidWinRect_t stVidLayerDispWin;
    HalDispVideoLyaerSize_t stVidLayerSize;
    HalDispPixelFormat_e ePixFormat;
} HalDispVideoLayerAttr_t;

typedef struct
{
    unsigned char bEnbale;
} HalDispVideoLayerCompressAttr_t;

typedef struct
{
    HalDispVidWinRect_t stDispWin;
    short unsigned int u16SrcWidth;
    short unsigned int u16SrcHeight;
} HalDispInputPortAttr_t;

typedef struct
{
    HalDispPixelFormat_e ePixelFormat;
    HalDispPixelCompressMode_e eCompressMode;
    HalDispTileMode_e eTileMode;
    long long unsigned int au64PhyAddr[3];
    long unsigned int au32Stride[3];
} HalDispVideoFrameData_t;

typedef struct
{
    unsigned char bEn;
    short unsigned int u16BuffHeight;
    short unsigned int u16BuffStartLine;
    HalDispDmaAccessType_e eAccessType;
} HalDispRingBuffAttr_t;

typedef struct
{
    HalDispRotateMode_e enRotate;
} HalDispInputPortRotate_t;

typedef struct
{
    HalDispTimeZoneType_e enType;
} HalDispTimeZone_t;

typedef struct
{
    short unsigned int u16InvalidArea[5];
} HalDispTimeZoneConfig_t;

typedef struct
{
    short unsigned int u16Htotal;
    short unsigned int u16Vtotal;
    short unsigned int u16HdeStart;
    short unsigned int u16VdeStart;
    short unsigned int u16Width;
    short unsigned int u16Height;
    unsigned char bInterlace;
    unsigned char bYuvOutput;
} HalDispDisplayInfo_t;

typedef struct
{
    unsigned char bEn[4];
    long unsigned int u32Rate[4];
    long unsigned int u32Num;
} HalDispClkConfig_t;

typedef struct
{
    long unsigned int u32PqFlags;
    long unsigned int u32DataSize;
    void *pData;
} HalDispPqConfig_t;

typedef struct
{
    HalDispDrvTruningType_e enType;
    short unsigned int u16Trim[3];
} HalDispDrvTurningConfig_t;

typedef struct
{
    long unsigned int u32DbgmgFlags;
    void *pData;
} HalDispDbgmgConfig_t;

typedef struct
{
    void *pCmdqInf;
    HalDispRegAccessType_e enType;
} HalDispRegAccessConfig_t;

typedef struct
{
    void *pCmdqInf;
    unsigned char bEnable;
} HalDispRegFlipConfig_t;

typedef struct
{
    long unsigned int u32WaitType;
    void *pCmdqInf;
} HalDispRegWaitDoneConfig_t;

typedef struct
{
    long unsigned int u32DevId;
    void *pCmdqInf;
} HalDispCmdqInfConfig_t;

typedef struct
{
    void *pSrcDevCtx;
    void *pDestDevCtx;
} HalDispDmaBindConfig_t;

typedef struct
{
    HalDispDmaInputType_e eType;
    HalDispDmaPixelFormat_e ePixelFormat;
    HalDispPixelCompressMode_e eCompressMode;
    short unsigned int u16Width;
    short unsigned int u16Height;
} HalDispDmaInputConfig_t;

typedef struct
{
    HalDispDmaAccessType_e eAccessType;
    HalDispDmaOutputMode_e eMode;
    HalDispDmaPixelFormat_e ePixelFormat;
    HalDispPixelCompressMode_e eCompressMode;
    short unsigned int u16Width;
    short unsigned int u16Height;
} HalDispDmaOutputConfig_t;

typedef struct
{
    HalDispDmaInputConfig_t stInputCfg;
    HalDispDmaOutputConfig_t stOutputCfg;
} HalDispDmaAttrConfig_t;

typedef struct
{
    unsigned char bEn;
    long long unsigned int u64PhyAddr[3];
    long unsigned int u32Stride[3];
    short unsigned int u16RingBuffHeight;
    short unsigned int u16RingStartLine;
    short unsigned int u16FrameIdx;
} HalDispDmaBufferAttrConfig_t;

typedef struct
{
    HalDispHwInfoType_e eType;
    long unsigned int u32Id;
    long unsigned int u32Count;
} HalDispHwInfoConfig_t;

typedef struct
{
    unsigned char bEn;
} HalDispClkInitConfig_t;

typedef struct
{
    HalDispInternalConfigType_e eType;
    unsigned char bBootlogoEn;
    unsigned char u8ColorId;
    unsigned char u8GopBlendId;
} HalDispInternalConfig_t;

#endif
