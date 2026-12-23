#ifndef _MHAL_COMMON_H_
#define _MHAL_COMMON_H_


typedef unsigned char MS_U8;

typedef short unsigned int MS_U16;

typedef unsigned int MS_U32;

typedef long long unsigned int MS_U64;

typedef signed char MS_S8;

typedef short int MS_S16;

typedef int MS_S32;

typedef MS_U64 MS_PHYADDR;

typedef MS_U64 MS_PHY;

typedef unsigned char MS_BOOL;

typedef void VOID;

typedef enum
{
    E_MHAL_ERR_INVALID_DEVID = 1,
    E_MHAL_ERR_INVALID_CHNID = 2,
    E_MHAL_ERR_ILLEGAL_PARAM = 3,
    E_MHAL_ERR_EXIST = 4,
    E_MHAL_ERR_UNEXIST = 5,
    E_MHAL_ERR_NULL_PTR = 6,
    E_MHAL_ERR_NOT_CONFIG = 7,
    E_MHAL_ERR_NOT_SUPPORT = 8,
    E_MHAL_ERR_NOT_PERM = 9,
    E_MHAL_ERR_NOMEM = 12,
    E_MHAL_ERR_NOBUF = 13,
    E_MHAL_ERR_BUF_EMPTY = 14,
    E_MHAL_ERR_BUF_FULL = 15,
    E_MHAL_ERR_SYS_NOTREADY = 16,
    E_MHAL_ERR_BADADDR = 17,
    E_MHAL_ERR_BUSY = 18,
    E_MHAL_ERR_BUTT = 63,
} MHAL_ErrCode_e;

typedef enum
{
    E_MHAL_PIXEL_FRAME_YUV422_YUYV = 0,
    E_MHAL_PIXEL_FRAME_ARGB8888 = 1,
    E_MHAL_PIXEL_FRAME_ABGR8888 = 2,
    E_MHAL_PIXEL_FRAME_BGRA8888 = 3,
    E_MHAL_PIXEL_FRAME_RGB565 = 4,
    E_MHAL_PIXEL_FRAME_ARGB1555 = 5,
    E_MHAL_PIXEL_FRAME_ARGB4444 = 6,
    E_MHAL_PIXEL_FRAME_I2 = 7,
    E_MHAL_PIXEL_FRAME_I4 = 8,
    E_MHAL_PIXEL_FRAME_I8 = 9,
    E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 10,
    E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
    E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 = 12,
    E_MHAL_PIXEL_FRAME_YUV_MST_420 = 13,
    E_MHAL_PIXEL_FRAME_YUV422_UYVY = 14,
    E_MHAL_PIXEL_FRAME_YUV422_YVYU = 15,
    E_MHAL_PIXEL_FRAME_YUV422_VYUY = 16,
    E_MHAL_PIXEL_FRAME_YUV422_PLANAR = 17,
    E_MHAL_PIXEL_FRAME_YUV420_PLANAR = 18,
    E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264 = 19,
    E_MHAL_PIXEL_FRAME_YC420_MSTTILE2_H265 = 20,
    E_MHAL_PIXEL_FRAME_YC420_MSTTILE3_H265 = 21,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_RG = 22,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_GR = 23,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_BG = 24,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_GB = 25,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_10BPP_RG = 26,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_10BPP_GR = 27,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_10BPP_BG = 28,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_10BPP_GB = 29,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_12BPP_RG = 30,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_12BPP_GR = 31,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_12BPP_BG = 32,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_12BPP_GB = 33,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_14BPP_RG = 34,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_14BPP_GR = 35,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_14BPP_BG = 36,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_14BPP_GB = 37,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_16BPP_RG = 38,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_16BPP_GR = 39,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_16BPP_BG = 40,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_16BPP_GB = 41,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_RG = 42,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_GR = 43,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_BG = 44,
    E_MHAL_PIXEL_FRAME_RGB_BAYER_GB = 45,
    E_MHAL_PIXEL_FRAME_RGBIR_R0 = 46,
    E_MHAL_PIXEL_FRAME_RGBIR_G0 = 47,
    E_MHAL_PIXEL_FRAME_RGBIR_B0 = 48,
    E_MHAL_PIXEL_FRAME_RGBIR_G1 = 49,
    E_MHAL_PIXEL_FRAME_RGBIR_G2 = 50,
    E_MHAL_PIXEL_FRAME_RGBIR_I0 = 51,
    E_MHAL_PIXEL_FRAME_RGBIR_G3 = 52,
    E_MHAL_PIXEL_FRAME_RGBIR_I1 = 53,
    E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE = 54,
    E_MHAL_PIXEL_FRAME_RGB101010 = 55,
    E_MHAL_PIXEL_FRAME_FORMAT_MAX = 56,
} MHalPixelFormat_e;

typedef enum
{
    E_MHAL_DATA_PRECISION_8BPP = 0,
    E_MHAL_DATA_PRECISION_10BPP = 1,
    E_MHAL_DATA_PRECISION_12BPP = 2,
    E_MHAL_DATA_PRECISION_14BPP = 3,
    E_MHAL_DATA_PRECISION_16BPP = 4,
    E_MHAL_DATA_PRECISION_16BPP_Mode2 = 5,
    E_MHAL_DATA_PRECISION_MAX = 6,
} MHalDataPrecision_e;

typedef enum
{
    E_MHAL_CRC_OFF = 0,
    E_MHAL_CRC_FRM_LAST = 1,
    E_MHAL_CRC_AFTER_FRM = 2,
    E_MHAL_RGB_ONLY_CAL = 3,
} MHalCrcMode_e;

typedef enum
{
    E_MHAL_COMPRESS_MODE_NONE = 0,
    E_MHAL_COMPRESS_MODE_SEG = 1,
    E_MHAL_COMPRESS_MODE_LINE = 2,
    E_MHAL_COMPRESS_MODE_FRAME = 3,
    E_MHAL_COMPRESS_MODE_TO_8BIT = 4,
    E_MHAL_COMPRESS_MODE_TO_6BIT = 5,
    E_MHAL_COMPRESS_MODE_IFC = 6,
    E_MHAL_COMPRESS_MODE_SFBC0 = 7,
    E_MHAL_COMPRESS_MODE_SFBC1 = 8,
    E_MHAL_COMPRESS_MODE_SFBC2 = 9,
    E_MHAL_COMPRESS_MODE_BUTT = 10,
    E_MHAL_COMPRESS_MODE_MAX = 11,
} MHalPixelCompressMode_e;

typedef enum
{
    E_MHAL_FRAME_SCAN_MODE_PROGRESSIVE = 0,
    E_MHAL_FRAME_SCAN_MODE_INTERLACE = 1,
    E_MHAL_FRAME_SCAN_MODE_MAX = 2,
} MHalFrameScanMode_e;

typedef enum
{
    E_MHAL_FIELDTYPE_NONE = 0,
    E_MHAL_FIELDTYPE_TOP = 1,
    E_MHAL_FIELDTYPE_BOTTOM = 2,
    E_MHAL_FIELDTYPE_BOTH = 3,
    E_MHAL_FIELDTYPE_NUM = 4,
} MHalFieldType_e;

struct MHalWindowRect_s
{
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
};

typedef struct MHalWindowRect_s MHalWindowRect_t;

typedef enum
{
    E_MHAL_HDR_TYPE_OFF = 0,
    E_MHAL_HDR_TYPE_VC = 1,
    E_MHAL_HDR_TYPE_DOL = 2,
    E_MHAL_HDR_TYPE_EMBEDDED = 3,
    E_MHAL_HDR_TYPE_LI = 4,
    E_MHAL_HDR_TYPE_DCG = 5,
    E_MHAL_HDR_TYPE_MAX = 6,
} MHalHDRType_e;

typedef enum
{
    E_MHAL_HDR_SOURCE_VC0 = 0,
    E_MHAL_HDR_SOURCE_VC1 = 1,
    E_MHAL_HDR_SOURCE_VC2 = 2,
    E_MHAL_HDR_SOURCE_VC3 = 3,
    E_MHAL_HDR_SOURCE_MAX = 4,
} MHal_HDRSource_e;

typedef enum
{
    E_MHAL_SNR_PAD_ID_0 = 0,
    E_MHAL_SNR_PAD_ID_1 = 1,
    E_MHAL_SNR_PAD_ID_2 = 2,
    E_MHAL_SNR_PAD_ID_3 = 3,
    E_MHAL_SNR_PAD_ID_4 = 4,
    E_MHAL_SNR_PAD_ID_5 = 5,
    E_MHAL_SNR_PAD_ID_6 = 6,
    E_MHAL_SNR_PAD_ID_7 = 7,
    E_MHAL_SNR_PAD_ID_MAX = 8,
    E_MHAL_SNR_PAD_ID_NA = 255,
} MHal_SNR_PAD_ID_e;

typedef enum
{
    E_MHAL_MCLK_12MHZ = 0,
    E_MHAL_MCLK_18MHZ = 1,
    E_MHAL_MCLK_27MHZ = 2,
    E_MHAL_MCLK_36MHZ = 3,
    E_MHAL_MCLK_54MHZ = 4,
    E_MHAL_MCLK_108MHZ = 5,
    E_MHAL_MCLK_MAX = 6,
} MHal_VIF_MclkSource_e;

typedef enum
{
    E_MHAL_VIF_MODE_BT656 = 0,
    E_MHAL_VIF_MODE_DIGITAL_CAMERA = 1,
    E_MHAL_VIF_MODE_BT1120_STANDARD = 2,
    E_MHAL_VIF_MODE_BT1120_INTERLEAVED = 3,
    E_MHAL_VIF_MODE_MIPI = 4,
    E_MHAL_VIF_MODE_LVDS = 5,
    E_MHAL_VIF_MODE_MAX = 6,
} MHal_VIF_IntfMode_e;

typedef enum
{
    E_MHAL_VIF_CLK_EDGE_SINGLE_UP = 0,
    E_MHAL_VIF_CLK_EDGE_SINGLE_DOWN = 1,
    E_MHAL_VIF_CLK_EDGE_DOUBLE = 2,
    E_MHAL_VIF_CLK_EDGE_MAX = 3,
} MHal_VIF_ClkEdge_e;

typedef enum
{
    E_MHAL_VIF_PIN_POLAR_POS = 0,
    E_MHAL_VIF_PIN_POLAR_NEG = 1,
} MHal_VIF_Polar_e;

struct Mhal_VIF_SignalPolarity_s
{
    MHal_VIF_Polar_e eVsyncPolarity;
    MHal_VIF_Polar_e eHsyncPolarity;
    MHal_VIF_Polar_e ePclkPolarity;
    MS_U32 VsyncDelay;
    MS_U32 HsyncDelay;
    MS_U32 PclkDelay;
};

typedef struct Mhal_VIF_SignalPolarity_s MHal_VIF_SyncAttr_t;

typedef enum
{
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_PADMUX = 0,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_PARALLEL = 1,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_MIPI = 2,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_BT601 = 3,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_BT656 = 4,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_BT1120 = 5,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_LVDS = 6,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_I2C = 7,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_CLOCK = 8,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_GPIO = 9,
    E_MHAL_EXTERNAL_CONFIG_HW_CLASS_MAX = 10,
} MHal_ExternalConfigHwClass_e;

struct MHal_ExternalConfigMipi_s
{
    MS_U8 au8LaneSelect[16];
    MS_U8 au8LaneSwap[16];
    MS_U8 u8LaneNum;
    MS_U8 u8HdrLaneNum;
};

typedef struct MHal_ExternalConfigMipi_s MHal_ExternalConfigMipi_t;

struct MHal_ExternalConfigLvds_s
{
    MS_U8 au8LaneSelect[16];
    MS_U8 au8LaneSwap[16];
    MS_U8 u8LaneNum;
    MS_U8 u8HdrLaneNum;
};

typedef struct MHal_ExternalConfigLvds_s MHal_ExternalConfigLvds_t;

struct MHal_ExternalConfigI2c_s
{
    MS_U32 u32BitRate;
    MS_U8 u8SlaveId;
    MS_U8 u8BusMaster;
};

typedef struct MHal_ExternalConfigI2c_s MHal_ExternalConfigI2c_t;

struct MHal_ExternalConfigClock_s
{
    MS_U32 u32Mclk;
};

typedef struct MHal_ExternalConfigClock_s MHal_ExternalConfigClock_t;

struct MHal_ExternalConfigCommon_s
{
    char sName[32];
    MS_S32 s32Value;
};

typedef struct MHal_ExternalConfigCommon_s MHal_ExternalConfigCommon_t;

typedef union
{
    MHal_ExternalConfigCommon_t tExtCfgPadMux;
    MHal_ExternalConfigMipi_t tExtCfgMipi;
    MHal_ExternalConfigLvds_t tExtCfgLvds;
    MHal_ExternalConfigI2c_t tExtCfgI2c;
    MHal_ExternalConfigClock_t tExtCfgClock;
    MHal_ExternalConfigCommon_t tExtCfgGpio;
} MHal_ExternalConfig_u;

#endif
