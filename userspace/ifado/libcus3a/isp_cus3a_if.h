#ifndef _ISP_CUS3A_IF_H_
#define _ISP_CUS3A_IF_H_

#include "cus3a_os.h"
#include "mi_isp_datatype.h"

typedef int s32;

#define CUS3A_VER_STR "CUS3A_V1.5"
#define CUS3A_VER_MAJOR 1
#define CUS3A_VER_MINOR 1

#define MAX_CUST_3A_DEV_NUM 1
#define MAX_CUST_3A_CHINFO_NUM 4

enum CUS_3A_ERR_CODE
{
    CUS_3A_SUCCESS,
    CUS_3A_ERROR = -1,
};

typedef enum
{
    E_ISP_CH_0,
    E_ISP_CH_1,
    E_ISP_CH_2,
    E_ISP_CH_3,
    E_ISP_CH_4,
    E_ISP_CH_5,
    E_ISP_CH_6,
    E_ISP_CH_7,
    E_ISP_CH_8,
    E_ISP_CH_9,
    E_ISP_CH_10,
    E_ISP_CH_11,
    E_ISP_CH_12,
    E_ISP_CH_13,
    E_ISP_CH_14,
    E_ISP_CH_15,
    E_ISP_CH_MAX,
} CUS3A_ISP_CH_e;

typedef enum
{
    E_ISP_DEV_0,
    E_ISP_DEV_1,
    E_ISP_DEV_MAX,
} CUS3A_ISP_DEV_e;

typedef enum
{
    E_ALGO_TYPE_AE,
    E_ALGO_TYPE_AWB,
    E_ALGO_TYPE_AF,
    E_ALGO_TYPE_MAX,
} CUS3A_ALGO_TYPE_e;

typedef enum
{
    E_ALGO_ADAPTOR_NATIVE,
    E_ALGO_ADAPTOR_1,
    E_ALGO_ADAPTOR_MAX,
} CUS3A_ALGO_ADAPTOR_e;

typedef struct
{
    u8 r;
    u8 g;
    u8 b;
} ISP_AWB_SAMPLE;

typedef struct
{
    u32 Size;
    u32 AvgBlkX;
    u32 AvgBlkY;
    u32 CurRGain;
    u32 CurGGain;
    u32 CurBGain;
    ISP_AWB_SAMPLE *avgs;
    u8 HDRMode;
    ISP_AWB_SAMPLE *pAwbStatisShort;
    s32 i4BVx16384;
    u32 WeightY;
    u32 nTotalStatsNum;
    u32 nNextStatsOffset;
} ISP_AWB_INFO;

typedef struct isp_awb_result
{
    u32 Size;
    u32 Change;
    u32 R_gain;
    u32 G_gain;
    u32 B_gain;
    u32 ColorTmp;
} ISP_AWB_RESULT;

typedef struct
{
    u8 r;
    u8 g;
    u8 b;
    u8 y;
} ISP_AE_SAMPLE;

typedef struct
{
    u16 u2HistY[128];
} __attribute__((packed)) ISP_HISTX;

typedef struct
{
    u16 u2IRHist[256];
} __attribute__((packed)) ISP_IR_HISTX;

typedef struct
{
    u32 Size;
    ISP_HISTX *hist1;
    ISP_HISTX *hist2;
    ISP_IR_HISTX *histIR;
    u32 AvgBlkX;
    u32 AvgBlkY;
    ISP_AE_SAMPLE *avgs;
    u32 FNx10;
    u32 Shutter;
    u32 SensorGain;
    u32 IspGain;
    u32 ShutterHDRShort;
    u32 SensorGainHDRShort;
    u32 IspGainHDRShort;
    u32 ShutterHDRMedium;
    u32 SensorGainHDRMedium;
    u32 IspGainHDRMedium;
    u32 PreWeightY;
    u32 PreAvgY;
    u8 HDRCtlMode;
    u32 CurFPS;
    ISP_HISTX *hist1_short;
    ISP_HISTX *hist2_short;
    u32 nTotalStatsNum;
    u32 nNextStatsOffset;
    u32 u32SensorDelayValidStatsFrame;
} ISP_AE_INFO;

typedef struct
{
    u32 Size;
    u32 Change;
    u32 FNx10;
    u32 Shutter;
    u32 SensorGain;
    u32 IspGain;
    u32 ShutterHdrShort;
    u32 SensorGainHdrShort;
    u32 IspGainHdrShort;
    u32 ShutterHdrMedium;
    u32 SensorGainHdrMedium;
    u32 IspGainHdrMedium;
    s32 i4BVx16384;
    u32 WeightY;
    u32 AvgY;
    u32 DebandFPS;
    u16 GMBlendRatio;
    u32 HdrRatio;
    u32 HdrRatio1;
} ISP_AE_RESULT;

typedef struct _isp_ae_init_param
{
    u32 Size;
    char sensor_id[32];
    u32 FNx10;
    u32 shutter_min;
    u32 sensor_gain_min;
    u32 shutterHDRShort_min;
    u32 sensor_gainHDRShort_min;
    u32 shutterHDRMedium_min;
    u32 sensor_gainHDRMedium_min;
    u32 fps;
    u32 shutter;
    u32 shutter_step;
    u32 shutterHDRShort_step;
    u32 shutterHDRMedium_step;
    u32 sensor_gain;
    u32 isp_gain;
    u32 isp_gain_max;
    u32 shutter_max;
    u32 sensor_gain_max;
    u32 shutterHDRShort_max;
    u32 sensor_gainHDRShort_max;
    u32 shutterHDRMedium_max;
    u32 sensor_gainHDRMedium_max;
    u32 AvgBlkX;
    u32 AvgBlkY;
} ISP_AE_INIT_PARAM;

typedef enum
{
    ISP_AE_CMD_MAX,
} ISP_AE_CTRL_CMD;

typedef struct
{
    u32 start_x;
    u32 start_y;
    u32 end_x;
    u32 end_y;
} ISP_AF_RECT;

typedef struct _isp_af_init_param
{
    u32 Size;
    ISP_AF_RECT af_stats_win[16];
    u32 CurPos;
    u32 MinPos;
    u32 MaxPos;
    u32 MinStep;
    u32 MaxStep;
} ISP_AF_INIT_PARAM;

typedef enum
{
    ISP_AF_CMD_MAX,
} ISP_AF_CTRL_CMD;

typedef struct
{
    u8 high_iir[80];
    u8 low_iir[80];
    u8 luma[80];
    u8 sobel_v[80];
    u8 sobel_h[80];
    u8 ysat[48];
} ISP_AF_INFO_STATS_PARAM_t;

typedef struct
{
    ISP_AF_INFO_STATS_PARAM_t stParaAPI[16];
} ISP_AF_INFO_STATS;

typedef struct
{
    u32 Size;
    ISP_AF_INFO_STATS *pStats;
    u32 CurPos;
    u32 MinPos;
    u32 MaxPos;
} ISP_AF_INFO;

typedef struct
{
    u32 Size;
    u32 Change;
    u32 NextPos;
} ISP_AF_RESULT;

typedef struct isp_ae_interface
{
    void *pdata;
    int (*init)(void *, ISP_AE_INIT_PARAM *);
    void (*release)(void *);
    void (*run)(void *, const ISP_AE_INFO *, ISP_AE_RESULT *);
    int (*ctrl)(void *, ISP_AE_CTRL_CMD, void *);
} ISP_AE_INTERFACE;

typedef struct _isp_awb_init_param
{
    u32 Size;
    u32 InitRgain;
    u32 InitGgain;
    u32 InitBgain;
} ISP_AWB_INIT_PARAM;

typedef enum
{
    ISP_AWB_CMD_MAX,
} ISP_AWB_CTRL_CMD;

typedef struct isp_awb_interface
{
    void *pdata;
    int (*init)(void *, ISP_AWB_INIT_PARAM *);
    void (*release)(void *);
    void (*run)(void *, const ISP_AWB_INFO *, ISP_AWB_RESULT *);
    int (*ctrl)(void *, ISP_AWB_CTRL_CMD, void *);
} ISP_AWB_INTERFACE;

typedef struct isp_af_interface
{
    void *pdata;
    int (*init)(void *, ISP_AF_INIT_PARAM *);
    void (*release)(void *);
    void (*run)(void *, const ISP_AF_INFO *, ISP_AF_RESULT *);
    int (*ctrl)(void *, ISP_AF_CTRL_CMD, void *);
} ISP_AF_INTERFACE;

typedef enum
{
    E_ALGO_STATUS_UNINIT,
    E_ALGO_STATUS_RUNNING,
} CUS3A_ALGO_STATUS_e;

typedef struct
{
    CUS3A_ALGO_STATUS_e Ae;
    CUS3A_ALGO_STATUS_e Awb;
    CUS3A_ALGO_STATUS_e Af;
} CUS3A_ALGO_STATUS_t;

typedef enum
{
    E_CUS3A_MODE_NORMAL,
    E_CUS3A_MODE_OFF,
    E_CUS3A_MODE_INJECT,
    E_CUS3A_MODE_MAX,
} CUS3A_RUN_MODE_e;

int CUS3A_Init(CUS3A_ISP_DEV_e eDev);
void CUS3A_Release(CUS3A_ISP_DEV_e eDev);
int CUS3A_EnableUserspaceAE(u32 nDev, u32 nCh, u8 bEn);
int CUS3A_EnableUserspaceAWB(u32 nDev, u32 nCh, u8 bEn);
int CUS3A_EnableUserspaceAF(u32 nDev, u32 nCh, u8 bEn);
s32 CUS3A_IspApiSet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
s32 CUS3A_IspApiGet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
MI_S32 Cus3A_SetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData);
MI_S32 Cus3A_GetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData);

#endif
