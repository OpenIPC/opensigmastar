#ifndef _MI_SENSOR_CUST_DATATYPE_H_
#define _MI_SENSOR_CUST_DATATYPE_H_

#include "mi_sensor_datatype.h"

#define IOCTL_MI_CSI_CMD_INIT CAM_OS_IOW('i', E_MI_CSI_CMD_INIT, MI_SNR_CsiInit_t)
#define IOCTL_MI_CSI_CMD_DEINIT CAM_OS_IOW('i', E_MI_CSI_CMD_DEINIT, MI_SNR_CsiDeInit_t)
#define IOCTL_MI_CSI_CMD_SET_CLK CAM_OS_IOW('i', E_MI_CSI_CMD_SET_CLK, MI_SNR_CsiClk_t)
#define IOCTL_MI_CSI_CMD_SET_LANE CAM_OS_IOW('i', E_MI_CSI_CMD_SET_LANE, MI_SNR_CsiLane_t)
#define IOCTL_MI_CSI_CMD_SET_LONG_PKT CAM_OS_IOW('i', E_MI_CSI_CMD_SET_LONG_PKT, MI_SNR_CsiLongPktType_t)
#define IOCTL_MI_CSI_CMD_SET_HDR_MODE CAM_OS_IOW('i', E_MI_CSI_CMD_SET_HDR_MODE, MI_SNR_CsiHdrModeType_t)
#define IOCTL_MI_CSI_CMD_SET_PATTERN_GEN CAM_OS_IOW('i', E_MI_CSI_CMD_SET_PATTERN_GEN, MI_SNR_CsiPatGen_t)
#define IOCTL_MI_CSI_CMD_SET_CLK_DATA_SKIP CAM_OS_IOW('i', E_MI_CSI_CMD_SET_CLK_DATA_SKIP, MI_SNR_CsiSkip_t)
#define IOCTL_MI_CSI_CMD_SET_YUV_ORDER_SWAP CAM_OS_IOW('i', E_MI_CSI_CMD_SET_YUV_ORDER_SWAP, MI_SNR_CsiYcSwap_t)

typedef enum
{
    E_MI_CSI_CMD_INIT,
    E_MI_CSI_CMD_DEINIT,
    E_MI_CSI_CMD_SET_CLK,
    E_MI_CSI_CMD_SET_LANE,
    E_MI_CSI_CMD_SET_LONG_PKT,
    E_MI_CSI_CMD_SET_HDR_MODE,
    E_MI_CSI_CMD_SET_PATTERN_GEN,
    E_MI_CSI_CMD_SET_CLK_DATA_SKIP,
    E_MI_CSI_CMD_SET_YUV_ORDER_SWAP,
    E_MI_CSI_CMD_MAX,
} MI_SNR_CsiCmd_e;

typedef enum
{
    E_MI_CSI_MAC_CLK_DISABLE = -1,
    E_MI_CSI_MAC_CLK_432M,
    E_MI_CSI_MAC_CLK_384M,
    E_MI_CSI_MAC_CLK_345M,
    E_MI_CSI_MAC_CLK_320M,
    E_MI_CSI_MAC_CLK_288M,
    E_MI_CSI_MAC_CLK_240M,
    E_MI_CSI_MAC_CLK_216M,
    E_MI_CSI_MAC_CLK_172M,
    E_MI_CSI_MAC_CLK_144M,
} MI_SNR_CsiMacClk_e;

typedef enum
{
    E_MI_SNR_MCLK_ID_27MHZ,
    E_MI_SNR_MCLK_ID_21P6MHZ,
    E_MI_SNR_MCLK_ID_12MHZ,
    E_MI_SNR_MCLK_ID_5P4MHZ,
    E_MI_SNR_MCLK_ID_36MHZ,
    E_MI_SNR_MCLK_ID_54MHZ,
    E_MI_SNR_MCLK_ID_43P2MHZ,
    E_MI_SNR_MCLK_ID_61P7MHZ,
    E_MI_SNR_MCLK_ID_72MHZ,
    E_MI_SNR_MCLK_ID_48MHZ,
    E_MI_SNR_MCLK_ID_24MHZ,
    E_MI_SNR_MCLK_ID_37P125MHZ,
    E_MI_SNR_MCLK_ID_MAX,
} MI_SNR_MclkId_e;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U8 u8LaneNum;
    MI_U8 u8LaneEn;
    MI_U8 u8HdrEn;
    MI_U32 u32CtlCfg0_15;
    MI_U32 u32CtlCfg16_31;
    MI_U32 u32CtlCfg32_47;
    MI_SNR_HDRType_e eCsiHdrMode;
    MI_SNR_CsiMacClk_e eClkValId;
} MI_SNR_CsiInit_t;

typedef struct
{
    MI_U8 u8SnrPad;
} MI_SNR_CsiDeInit_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U32 u32RxClkSkipNs;
    MI_U32 u32RxDataSkipNs;
} MI_SNR_CsiClkDataSkip_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U8 u8UserDef;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32PktBit;
} MI_SNR_CsiUserDefDataType_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_SNR_CsiMacClk_e eClkValId;
} MI_SNR_CsiClk_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U8 u8LaneNum;
    MI_U8 u8LaneEn;
} MI_SNR_CsiLane_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U32 u32CtlCfg0_15;
    MI_U32 u32CtlCfg16_31;
    MI_U32 u32CtlCfg32_47;
} MI_SNR_CsiLongPktType_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U8 u8HdrEn;
    MI_SNR_HDRType_e eCsiHdrMode;
} MI_SNR_CsiHdrModeType_t;

typedef enum
{
    E_MI_CSI_PAT_DATA_PREC_RAW10,
    E_MI_CSI_PAT_DATA_PREC_RAW12,
    E_MI_CSI_PAT_DATA_PREC_MAX,
} MI_SNR_CsiPatDataPrec_e;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U8 u8En;
    MI_U8 u8LaneNum;
    MI_U16 u16Height;
    MI_U16 u16Width;
    MI_U16 u16Hblank;
    MI_U16 u16Vblank;
    MI_SNR_CsiPatDataPrec_e u16DataPrec;
} MI_SNR_CsiPatGen_t;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_U32 u32rxClkSkipNs;
    MI_U32 u32rxDataSkipNs;
} MI_SNR_CsiSkip_t;

typedef enum
{
    E_MI_CSI_YUV422_8BIT_OUT_YUYV,
    E_MI_CSI_YUV422_8BIT_OUT_UYVY,
    E_MI_CSI_YUV422_8BIT_OUT_MAX,
} MI_SNR_CsiYcSwap_e;

typedef struct
{
    MI_U8 u8SnrPad;
    MI_SNR_CsiYcSwap_e eYcSwap;
} MI_SNR_CsiYcSwap_t;

#endif
