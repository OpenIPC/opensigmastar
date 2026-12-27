#ifndef _ISP_CUS3A_IF_H_
#define _ISP_CUS3A_IF_H_

#include "cam_os_wrapper.h"
#include "mi_isp_hw_dep_datatype.h"

#define CUS3A_VER_STR "CUS3A_V1.5"
#define CUS3A_VER_MAJOR 1
#define CUS3A_VER_MINOR 1
#define MV_WIN_NUM 25
#define CAM20_AUTO_NUM 16
#define CAM20_SDC_CTRL_ITEM_NUMBER 2
#define AWB_LV_CT_TBL_NUM 18
#define AWB_CT_TBL_NUM 10
#define MS_GAMMA_TBL 256
#define MS_ALSC_TBL_W 61
#define MS_ALSC_TBL_H 69
#define MS_ALSC_TBL 4209
#define MS_SDC_TBL 1024
#define MS_FPN_TBL 4000
#define MS_YUVGAMA_Y_TBL 256
#define MS_YUVGAMA_VU_TBL 128
#define MS_WDR_LOC_TBL 88
#define MS_CAM_AF_MAX_WIN_NUM 16
#define MAX_CUST_3A_CHINFO_NUM (16)
#define MAX_CUST_3A_DEV_NUM (1)
#define _3A_ROW (128)
#define _3A_COL (90)
#define _3A_HIST_BIN0 (40)
#define _3A_HIST_BINX (128)
#define _3A_IR_HIST_BIN (256)

typedef enum CUS_3A_ERR_CODE
{
    CUS_3A_SUCCESS,
    CUS_3A_ERROR = -1,
} CUS3A_ERR_CODE;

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
    E_ALGO_TYPE_AE_USERSPACE_SNR,
    E_ALGO_TYPE_MAX,
} CUS3A_ALGO_TYPE_e;

typedef enum
{
    E_ALGO_ADAPTOR_NATIVE,
    E_ALGO_ADAPTOR_1,
    E_ALGO_ADAPTOR_MAX,
} CUS3A_ALGO_ADAPTOR_e;

typedef enum
{
    CUS3A_CMD_ACK,
    CUS3A_CMD_MAX,
} CUS3A_CMD_ID_e;

typedef struct
{
    CUS3A_ISP_DEV_e eDev;
    CUS3A_ISP_CH_e eCh;
    CUS3A_ALGO_TYPE_e eType;
    u8 bEn;
} ISP_ALGO_ACK_t;

typedef struct
{
    u32 nCmdID;
    union
    {
        ISP_ALGO_ACK_t tAlgoAck;
    };
} CUS3A_CMD_t;

typedef struct
{
    u8 r;
    u8 g;
    u8 b;
} __attribute__((aligned(1))) ISP_AWB_SAMPLE;

typedef struct _isp_awb_init_param
{
    u32 Size;
    u32 InitRgain;
    u32 InitGgain;
    u32 InitBgain;
} ISP_AWB_INIT_PARAM;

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
} __attribute__((aligned(1))) ISP_AE_SAMPLE;

typedef struct
{
    u16 u2HistY[_3A_HIST_BINX];
} __attribute__((packed, aligned(1))) ISP_HISTX;

typedef struct
{
    u16 u2IRHist[_3A_IR_HIST_BIN];
} __attribute__((packed, aligned(1))) ISP_IR_HISTX;

typedef struct _isp_ae_init_param
{
    u32 Size;
    char sensor_id[32];
    u32 FNx10;
    u32 shutter_min[3];
    u32 sensor_gain_min[3];
    u32 shutter_max[3];
    u32 sensor_gain_max[3];
    u32 shutter_step[3];
    u32 fps;
    u32 shutter;
    u32 sensor_gain;
    u32 isp_gain;
    u32 isp_gain_max;
    u32 AvgBlkX;
    u32 AvgBlkY;
} ISP_AE_INIT_PARAM;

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
    u32 Shutter[3];
    u32 SensorGain[3];
    u32 IspGain[3];
    u32 HDRCtlMode;
    u32 hdrCfgType;
    u32 PreWeightY;
    u32 PreAvgY;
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
    u32 Shutter[3];
    u32 SensorGain[3];
    u32 IspGain[3];
    s32 i4BVx16384;
    u32 WeightY;
    u32 AvgY;
    u32 DebandFPS;
    u16 GMBlendRatio;
    u32 HdrRatio[2];
    u32 SceneTargetx10;
} ISP_AE_RESULT;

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
    u8 ysat[64];
} ISP_AF_INFO_STATS_PARAM_t;

typedef struct
{
    ISP_AF_INFO_STATS_PARAM_t stParaAPI[MS_CAM_AF_MAX_WIN_NUM];
} ISP_AF_INFO_STATS;

typedef struct
{
    u32 Size;
    ISP_AF_INFO_STATS *pStats;
    u32 CurPos;
    u32 MinPos;
    u32 MaxPos;
    u32 nTotalStatsNum;
    u32 nNextStatsOffset;
    u8 splitRows;
    u8 splitCols;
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

typedef struct isp_userspace_snr_interface
{
    void *pdata;
    void (*run)(void *, const CusUserSnrRegInfo_t *, CusUserSnrRegInfo_t *);
} ISP_USERSPACE_SNR_INTERFACE;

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

typedef u32 CUS3A_EventHandle;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int CUS3A_GetVersion(char *pVerStr);
int CUS3A_Init(CUS3A_ISP_DEV_e eDev);
void CUS3A_Release(CUS3A_ISP_DEV_e eDev);
int CUS3A_RegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AE_INTERFACE *pAE, ISP_AWB_INTERFACE *pAWB,
                       ISP_AF_INTERFACE *pAF);
int CUS3A_RegInterfaceEX(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType, void *pAlgo);
int CUS3A_SetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType);
int CUS3A_GetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_TYPE_e eType);
int CUS3A_GetAlgoStatus(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_STATUS_t *pStatus);
int CUS3A_SetRunMode(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_RUN_MODE_e eMode);
int CUS3A_RunOnce(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
int CUS3A_RunOnceEn(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, u8 bAeEn, u8 bAwbEn, u8 bAfEn);
int CUS3A_CreateChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
int CUS3A_DestroyChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
void *pAllocDmaBuffer(const char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pMiuAddr, u8 bCache);
int FreeDmaBuffer(const char *pName, u32 u32MiuAddr, void *pVirtAddr, u32 u32FreeSize);
int Cus3AOpenIspFrameSync(int *fd);
int Cus3ACloseIspFrameSync(int fd);
unsigned int Cus3AWaitIspFrameSync(int fd, int timeout);
int CUS3A_AeAvgDownSample(const ISP_AE_SAMPLE *pInBuf, ISP_AE_SAMPLE *pOutBuf, unsigned int nInBlkX,
                          unsigned int nInBlkY, unsigned int nOutBlkX, unsigned int nOutBlkY);

#ifdef __cplusplus
}
#endif

#endif
