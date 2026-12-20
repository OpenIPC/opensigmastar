#ifndef _CHIP_COMMON_MIPITX_HAL_MERCURY6_PUB_HAL_MIPITX_CSI_ST_H_
#define _CHIP_COMMON_MIPITX_HAL_MERCURY6_PUB_HAL_MIPITX_CSI_ST_H_


typedef enum
{
    E_HAL_MIPITX_CSI_QUERY_RET_OK = 0,
    E_HAL_MIPITX_CSI_QUERY_RET_CFGERR = 1,
    E_HAL_MIPITX_CSI_QUERY_RET_NOTSUPPORT = 2,
    E_HAL_MIPITX_CSI_QUERY_RET_NONEED = 3,
} HalMipiTxCsiQueryRet_e;

typedef enum
{
    E_HAL_MIPITX_CSI_CLK_100M = 0,
    E_HAL_MIPITX_CSI_CLK_160M = 1,
    E_HAL_MIPITX_CSI_CLK_144M = 2,
    E_HAL_MIPITX_CSI_CLK_108M = 3,
    E_HAL_MIPITX_CSI_CLK_216M = 4,
    E_HAL_MIPITX_CSI_CLK_240M = 5,
    E_HAL_MIPITX_CSI_CLK_288M = 6,
    E_HAL_MIPITX_CSI_CLK_320M = 7,
    E_HAL_MIPITX_CSI_CLK_TYPE = 8,
} HalMipiTxCsiClkType_e;

typedef enum
{
    E_HAL_MIPITX_CSI_QUERY_PARAM = 0,
    E_HAL_MIPITX_CSI_QUERY_MIPI_TIMING_CFG = 1,
    E_HAL_MIPITX_CSI_QUERY_PROCESS = 2,
    E_HAL_MIPITX_CSI_QUERY_MAX = 3,
} HalMipiTxCsiQueryType_e;

typedef enum
{
    E_HAL_MIPITX_CSI_CH_SWAP_0 = 0,
    E_HAL_MIPITX_CSI_CH_SWAP_1 = 1,
    E_HAL_MIPITX_CSI_CH_SWAP_2 = 2,
    E_HAL_MIPITX_CSI_CH_SWAP_3 = 3,
    E_HAL_MIPITX_CSI_CH_SWAP_4 = 4,
} HalMipiTxCsiChannelSwapType_e;

typedef enum
{
    E_HAL_MIPITX_CSI_DATA_TYPE_RGB565 = 0,
    E_HAL_MIPITX_CSI_DATA_TYPE_YUV420 = 1,
    E_HAL_MIPITX_CSI_DATA_TYPE_YUV420_LEGACY = 2,
    E_HAL_MIPITX_CSI_DATA_TYPE_YUV422 = 4,
    E_HAL_MIPITX_CSI_DATA_TYPE_RAW8 = 5,
    E_HAL_MIPITX_CSI_DATA_TYPE_RAW10 = 6,
    E_HAL_MIPITX_CSI_DATA_TYPE_GENERIC_8BIT = 7,
    E_HAL_MIPITX_CSI_DATA_TYPE_RAW12 = 8,
    E_HAL_MIPITX_CSI_DATA_TYPE_RAW14 = 9,
} HalMipiTxCsiDataType_e;

typedef enum
{
    E_HAL_MIPITX_CSI_LANE_NUM_NONE = 0,
    E_HAL_MIPITX_CSI_LANE_NUM_1 = 1,
    E_HAL_MIPITX_CSI_LANE_NUM_2 = 2,
    E_HAL_MIPITX_CSI_LANE_NUM_3 = 3,
    E_HAL_MIPITX_CSI_LANE_NUM_4 = 4,
} HalMipiTxCsiLaneNum_e;

typedef struct
{
    unsigned char u8HsTrail;
    unsigned char u8HsPrpr;
    unsigned char u8HsZero;
    unsigned char u8ClkHsPrpr;
    unsigned char u8ClkHsPre;
    unsigned char u8ClkTrail;
    unsigned char u8ClkZero;
    unsigned char u8ClkHsPost;
    unsigned char u8Lpx;
} HalMipiTxCsiHwDphyTimingConfig_t;

typedef struct
{
    short unsigned int u16LpllLoopDiv;
    unsigned int u32Dclk;
    unsigned int u32DclkKbps;
    unsigned int u32Fps;
} HalMipiTxCsiHwLpllConfig_t;

typedef struct
{
    unsigned char bHsMlSwap[5];
    HalMipiTxCsiChannelSwapType_e enPolCh0;
    HalMipiTxCsiChannelSwapType_e enPolCh1;
    HalMipiTxCsiChannelSwapType_e enPolCh2;
    HalMipiTxCsiChannelSwapType_e enPolCh3;
    HalMipiTxCsiChannelSwapType_e enPolCh4;
} HalMipiTxCsiHwPolarityConfig_t;

typedef struct
{
    HalMipiTxCsiHwDphyTimingConfig_t stDphyTimingCfg;
    HalMipiTxCsiHwLpllConfig_t stLpllConfig;
    HalMipiTxCsiHwPolarityConfig_t stPolarityConfig;
} HalMipiTxCsiHwCtxContain_t;

typedef struct
{
    HalMipiTxCsiQueryType_e enQueryType;
    void *pInCfg;
    unsigned int u32CfgSize;
} HalMipiTxCsiQueryInConfig_t;

typedef struct
{
    HalMipiTxCsiQueryRet_e enQueryRet;
    void (*pSetFunc)(void *, void *);
} HalMipiTxCsiQueryOutConfig_t;

typedef struct
{
    HalMipiTxCsiQueryInConfig_t stInCfg;
    HalMipiTxCsiQueryOutConfig_t stOutCfg;
} HalMipiTxCsiQueryConfig_t;

typedef struct
{
    unsigned int u32Width;
    unsigned int u32Height;
    HalMipiTxCsiDataType_e enOutDataType;
    HalMipiTxCsiLaneNum_e enLaneNum;
    unsigned char u8DCLKDelay;
    unsigned int u32Dclk;
    HalMipiTxCsiChannelSwapType_e enCh[5];
    HalMipiTxCsiChannelSwapType_e eCh0;
    HalMipiTxCsiChannelSwapType_e eCh1;
    HalMipiTxCsiChannelSwapType_e eCh2;
    HalMipiTxCsiChannelSwapType_e eCh3;
    HalMipiTxCsiChannelSwapType_e eCh4;
} HalMipiTxCsiParamConfig_t;

typedef struct
{
    unsigned char u8Lpx;
    unsigned char u8ClkHsPrpr;
    unsigned char u8ClkZero;
    unsigned char u8ClkHsPre;
    unsigned char u8ClkHsPost;
    unsigned char u8ClkTrail;
    unsigned char u8HsPrpr;
    unsigned char u8HsZero;
    unsigned char u8HsTrail;
} HalMipiTxCsiMipiTimingConfig_t;

typedef struct
{
    unsigned char bEn;
    unsigned int u32TotalPixel;
    unsigned int u32PhyStartAddr;
    HalMipiTxCsiDataType_e enOutDataType;
} HalMipiTxCsiInputBufConfig_t;

#endif
