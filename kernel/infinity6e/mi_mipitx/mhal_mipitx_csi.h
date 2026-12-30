#ifndef _MHAL_MIPITX_CSI_H_
#define _MHAL_MIPITX_CSI_H_

#include "mhal_common.h"

typedef enum
{
    E_MHAL_MIPITX_CSI_CH_SWAP_0 = 0,
    E_MHAL_MIPITX_CSI_CH_SWAP_1 = 1,
    E_MHAL_MIPITX_CSI_CH_SWAP_2 = 2,
    E_MHAL_MIPITX_CSI_CH_SWAP_3 = 3,
    E_MHAL_MIPITX_CSI_CH_SWAP_4 = 4,
} MhalMipiTxCsiChannelSwapType_e;

typedef enum
{
    E_MHAL_MIPITX_CSI_DATA_TYPE_RGB565 = 0,
    E_MHAL_MIPITX_CSI_DATA_TYPE_YUV420 = 1,
    E_MHAL_MIPITX_CSI_DATA_TYPE_YUV420_LEGACY = 2,
    E_MHAL_MIPITX_CSI_DATA_TYPE_YUV422 = 4,
    E_MHAL_MIPITX_CSI_DATA_TYPE_RAW8 = 5,
    E_MHAL_MIPITX_CSI_DATA_TYPE_RAW10 = 6,
    E_MHAL_MIPITX_CSI_DATA_TYPE_GENERIC_8BIT = 7,
} MhalMipiTxCsiDataType_e;

typedef enum
{
    E_MHAL_MIPITX_CSI_LANE_NUM_NONE = 0,
    E_MHAL_MIPITX_CSI_LANE_NUM_1 = 1,
    E_MHAL_MIPITX_CSI_LANE_NUM_2 = 2,
    E_MHAL_MIPITX_CSI_LANE_NUM_3 = 3,
    E_MHAL_MIPITX_CSI_LANE_NUM_4 = 4,
} MhalMipiTxCsiLaneNum_e;

typedef enum
{
    E_MHAL_MIPITX_CSI_IRQ_NONE = 0,
    E_MHAL_MIPITX_CSI_IRQ_FRAMEDONE = 1,
} MHalMipiTxCsiIrqStatus_e;

typedef struct
{
    MS_U32 u32Width;
    MS_U32 u32Height;
    MhalMipiTxCsiDataType_e enOutDataType;
    MhalMipiTxCsiLaneNum_e enLaneNum;
    MS_U8 u8DCLKDelay;
    MS_U32 u32Dclk;
    MhalMipiTxCsiChannelSwapType_e eCh0;
    MhalMipiTxCsiChannelSwapType_e eCh1;
    MhalMipiTxCsiChannelSwapType_e eCh2;
    MhalMipiTxCsiChannelSwapType_e eCh3;
    MhalMipiTxCsiChannelSwapType_e eCh4;
} MhalMipiTxCsiParamConfig_t;

typedef struct
{
    MS_U8 u8Lpx;
    MS_U8 u8ClkHsPrpr;
    MS_U8 u8ClkZero;
    MS_U8 u8ClkHsPre;
    MS_U8 u8ClkHsPost;
    MS_U8 u8ClkTrail;
    MS_U8 u8HsPrpr;
    MS_U8 u8HsZero;
    MS_U8 u8HsTrail;
} MhalMipiTxCsiMipiTimingConfig_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U32 u32TotalPixel;
    MS_U32 u32PhyStartAddr;
    MhalMipiTxCsiDataType_e enOutDataType;
} MhalMipiTxCsiInputBufConfig_t;

MS_BOOL MhalMipiTxCsiCreateInstance(void **pCtx);

MS_BOOL MhalMipiTxCsiDestroyInstance(void *pCtx);

MS_BOOL MhalMipiTxCsiSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);

MS_BOOL MhalMipiTxCsiGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);

MS_BOOL MhalMipiTxCsiSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);

MS_BOOL MhalMipiTxCsiProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg);

MS_BOOL MHalMipiTxCsiGetIrqNum(unsigned int *piIrqNum);

MS_BOOL MHalMipiTxCsiEnableIrq(MS_BOOL bEn);

MHalMipiTxCsiIrqStatus_e MHalMipiTxCsiCheckIrq(void);

#endif
