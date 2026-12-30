#ifndef _MHAL_CHIP_COMMON_PANEL_HAL_INFINITY6B0_INC_HAL_PNL_LPLL_TBL_H_
#define _MHAL_CHIP_COMMON_PANEL_HAL_INFINITY6B0_INC_HAL_PNL_LPLL_TBL_H_

#define HAL_PNL_LPLL_REG_NUM    6
#define DATA_LANE_9MHZ     (9000000)
#define DATA_LANE_9_5MHZ   (9500000)
#define DATA_LANE_12_5MHZ  (12500000)
#define DATA_LANE_25MHZ    (25000000)
#define DATA_LANE_50MHZ    (50000000)
#define DATA_LANE_100MHZ   (100000000)
#define DATA_LANE_187_5MHZ (187500000)
#define DATA_LANE_200MHZ   (200000000)
#define DATA_LANE_400MHZ   (400000000)
#define DATA_LANE_800MHZ   (800000000)
#define DATA_LANE_1500MHZ  (1500000000)
#define IS_DATA_LANE_LESS_100M(bps)            ( bps <= DATA_LANE_100MHZ )
#define IS_DATA_LANE_BPS_100M_TO_200M(bps)     ( (bps > DATA_LANE_100MHZ) && (bps <= DATA_LANE_200MHZ ) )
#define IS_DATA_LANE_BPS_200M_TO_400M(bps)     ( (bps > DATA_LANE_200MHZ) && (bps <= DATA_LANE_400MHZ ) )
#define IS_DATA_LANE_BPS_400M_TO_800M(bps)     ( (bps > DATA_LANE_400MHZ) && (bps <= DATA_LANE_800MHZ ) )
#define IS_DATA_LANE_BPS_800M_TO_15000M(bps)   ( (bps > DATA_LANE_800MHZ) && (bps <= DATA_LANE_1500MHZ ) )
#define IS_DATA_LANE_LESS_9M(bps)              (  bps < DATA_LANE_9MHZ )
#define IS_DATA_LANE_BPS_9M_TO_9_5M(bps)       ( (bps >= DATA_LANE_9MHZ) && (bps < DATA_LANE_9_5MHZ ) )
#define IS_DATA_LANE_BPS_12_5M_TO_25M(bps)     ( (bps > DATA_LANE_12_5MHZ) && (bps <= DATA_LANE_25MHZ ) )
#define IS_DATA_LANE_BPS_25M_TO_50M(bps)       ( (bps > DATA_LANE_25MHZ) && (bps <= DATA_LANE_50MHZ ) )
#define IS_DATA_LANE_BPS_50M_TO_100M(bps)      ( (bps > DATA_LANE_50MHZ) && (bps <= DATA_LANE_100MHZ ) )
#define IS_DATA_LANE_BPS_100M_TO_187_5M(bps)   ( (bps > DATA_LANE_100MHZ) && (bps <= DATA_LANE_187_5MHZ ) )


typedef struct
{
    unsigned char address;
    short unsigned int value;
    short unsigned int mask;
} HalPnlLpllTbl_t;

extern HalPnlLpllTbl_t LPLLSettingTBL[5][20];

extern short unsigned int u16LoopGain[5];

extern short unsigned int u16LoopDiv[5];

#endif
