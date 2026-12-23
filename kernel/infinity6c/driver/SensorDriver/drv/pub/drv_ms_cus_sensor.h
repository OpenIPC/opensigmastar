#ifndef _DRIVER_SENSORDRIVER_DRV_PUB_DRV_MS_CUS_SENSOR_H_
#define _DRIVER_SENSORDRIVER_DRV_PUB_DRV_MS_CUS_SENSOR_H_

#include "cam_os_wrapper.h"
#include "sensor_i2c_api.h"
#include "sensor_spi_api.h"

struct _cus_camsensor_res
{
    u32 width;
    u32 height;
    u32 max_fps;
    u32 min_fps;
    u32 crop_start_x;
    u32 crop_start_y;
    u32 nOutputWidth;
    u32 nOutputHeight;
    char strResDesc[32];
    u32 nMinFrameLengthLine;
    u32 nRowTime;
} __attribute__((aligned(4)));

typedef struct _cus_camsensor_res cus_camsensor_res;

struct _cus_camsensor_res_list
{
    u32 num_res;
    u32 ulcur_res;
    cus_camsensor_res res[31] __attribute__((aligned(1)));
} __attribute__((aligned(4)));

typedef struct _cus_camsensor_res_list cus_camsensor_res_list;

typedef enum
{
    ISP_SOC = 0,
    ISP_EXT = 1,
} CUS_CAMSENSOR_ISPTYPE;

typedef enum
{
    CUS_BAYER_RG = 0,
    CUS_BAYER_GR = 1,
    CUS_BAYER_BG = 2,
    CUS_BAYER_GB = 3,
} CUS_SEN_BAYER;

typedef enum
{
    CUS_RGBIR_NONE = 0,
    CUS_RGBIR_R0 = 1,
    CUS_RGBIR_G0 = 2,
    CUS_RGBIR_B0 = 3,
    CUS_RGBIR_G1 = 4,
    CUS_RGBIR_G2 = 5,
    CUS_RGBIR_I0 = 6,
    CUS_RGBIR_G3 = 7,
    CUS_RGBIR_I1 = 8,
} CUS_SEN_RGBIR;

typedef enum
{
    CUS_ORIT_M0F0 = 0,
    CUS_ORIT_M1F0 = 1,
    CUS_ORIT_M0F1 = 2,
    CUS_ORIT_M1F1 = 3,
} CUS_CAMSENSOR_ORIT;

typedef enum
{
    CUS_SNR_ANADEC_STATUS_NO_READY = 0,
    CUS_SNR_ANADEC_STATUS_DISCNT = 1,
    CUS_SNR_ANADEC_STATUS_CONNECT = 2,
    CUS_SNR_ANADEC_STATUS_NUM = 3,
} CUS_SNR_Anadec_Status_e;

typedef enum
{
    CUS_SNR_ANADEC_TRANSFERMODE_CVBS = 0,
    CUS_SNR_ANADEC_TRANSFERMODE_CVI = 1,
    CUS_SNR_ANADEC_TRANSFERMODE_TVI = 2,
    CUS_SNR_ANADEC_TRANSFERMODE_AHD = 3,
    CUS_SNR_ANADEC_TRANSFERMODE_NUM = 4,
} CUS_SNR_Anadec_TransferMode_e;

typedef enum
{
    CUS_SNR_ANADEC_FORMAT_NTSC = 0,
    CUS_SNR_ANADEC_FORMAT_PAL = 1,
    CUS_SNR_ANADEC_FORMAT_NUM = 2,
} CUS_SNR_Anadec_Format_e;

typedef enum
{
    CUS_SNR_ANADEC_SRC_NO_READY = 0,
    CUS_SNR_ANADEC_SRC_DISCNT = 1,
    CUS_SNR_ANADEC_SRC_PAL = 2,
    CUS_SNR_ANADEC_SRC_NTSC = 3,
    CUS_SNR_ANADEC_SRC_HD_25P = 4,
    CUS_SNR_ANADEC_SRC_HD_30P = 5,
    CUS_SNR_ANADEC_SRC_HD_50P = 6,
    CUS_SNR_ANADEC_SRC_HD_60P = 7,
    CUS_SNR_ANADEC_SRC_FHD_25P = 8,
    CUS_SNR_ANADEC_SRC_FHD_30P = 9,
} CUS_SNR_ANADEC_SRC_TYPE;

struct CUS_SNR_Anadec_SrcAttr_s
{
    CUS_SNR_Anadec_Status_e eStatus;
    CUS_SNR_Anadec_TransferMode_e eTransferMode;
    CUS_SNR_Anadec_Format_e eFormat;
    u32 width;
    u32 height;
    u32 u32Fps;
};

typedef struct CUS_SNR_Anadec_SrcAttr_s CUS_SNR_Anadec_SrcAttr_t;

typedef enum
{
    CUS_FRAME_INACTIVE = 0,
    CUS_FRAME_ACTIVE = 1,
} CUS_CAMSENSOR_AE_STATUS_NOTIFY;

typedef enum
{
    CUS_SEN_8TO12_7074 = 0,
    CUS_SEN_8TO12_7000 = 1,
    CUS_SEN_8TO12_114118 = 2,
    CUS_SEN_8TO12_11400 = 3,
    CUS_SEN_10TO12_9098 = 4,
    CUS_SEN_10TO12_9000 = 5,
    CUS_SEN_10TO12_1121110 = 6,
    CUS_SEN_10TO12_11200 = 7,
} CUS_SEN_FMT_CONV_MODE;

typedef enum
{
    CUS_DATAPRECISION_8 = 0,
    CUS_DATAPRECISION_10 = 1,
    CUS_DATAPRECISION_16 = 2,
    CUS_DATAPRECISION_12 = 3,
    CUS_DATAPRECISION_14 = 4,
} CUS_DATAPRECISION;

typedef enum
{
    CUS_SENIF_BUS_PARL = 0,
    CUS_SENIF_BUS_MIPI = 1,
    CUS_SENIF_BUS_BT601 = 2,
    CUS_SENIF_BUS_BT656 = 3,
    CUS_SENIF_BUS_BT1120 = 4,
    CUS_SENIF_BUS_LVDS = 5,
    CUS_SENIF_BUS_MAX = 6,
} CUS_SENIF_BUS;

typedef enum
{
    CUS_CLK_POL_POS = 0,
    CUS_CLK_POL_NEG = 1,
} CUS_CLK_POL;

typedef enum
{
    CUS_CMU_CLK_27MHZ = 0,
    CUS_CMU_CLK_21P6MHZ = 1,
    CUS_CMU_CLK_12MHZ = 2,
    CUS_CMU_CLK_5P4MHZ = 3,
    CUS_CMU_CLK_36MHZ = 4,
    CUS_CMU_CLK_54MHZ = 5,
    CUS_CMU_CLK_43P2MHZ = 6,
    CUS_CMU_CLK_61P7MHZ = 7,
    CUS_CMU_CLK_72MHZ = 8,
    CUS_CMU_CLK_48MHZ = 9,
    CUS_CMU_CLK_24MHZ = 10,
    CUS_CMU_CLK_37P125MHZ = 11,
    CUS_CMU_CLK_LPLL_DIV1 = 12,
    CUS_CMU_CLK_LPLL_DIV2 = 13,
    CUS_CMU_CLK_LPLL_DIV4 = 14,
    CUS_CMU_CLK_LPLL_DIV8 = 15,
} CUS_MCLK_FREQ;

typedef enum
{
    CUS_VIF_BT656_EAV_DETECT = 0,
    CUS_VIF_BT656_SAV_DETECT = 1,
} CUS_VIF_BT656_CHANNEL_SELECT;

typedef enum
{
    CUS_VIF_BT656_VSYNC_DELAY_1LINE = 0,
    CUS_VIF_BT656_VSYNC_DELAY_2LINE = 1,
    CUS_VIF_BT656_VSYNC_DELAY_0LINE = 2,
    CUS_VIF_BT656_VSYNC_DELAY_AUTO = 3,
} CUS_VIF_BT656_VSYNC_DELAY;

typedef enum
{
    CUS_BT656_CLK_EDGE_SINGLE_UP = 0,
    CUS_BT656_CLK_EDGE_SINGLE_DOWN = 1,
    CUS_BT656_CLK_EDGE_DOUBLE = 2,
    CUS_BT656_CLK_EDGE_MAX = 3,
} CUS_BT656_ClkEdge_e;

typedef enum
{
    CUS_SENSOR_PAD_GROUP_A = 0,
    CUS_SENSOR_PAD_GROUP_B = 1,
    CUS_SENSOR_PAD_GROUP_C = 2,
    CUS_SENSOR_PAD_GROUP_D = 3,
} CUS_SENSOR_PAD_GROUP;

typedef struct
{
    unsigned int gain;
    unsigned int offset;
} CUS_GAIN_GAP_ARRAY;

typedef struct
{
    u32 length;
    u32 version;
} CUS_CAMSENSOR_CAP;

typedef struct
{
    u32 length;
    u32 max;
    u32 min;
    u32 step;
} CUS_SHUTTER_INFO;

typedef enum
{
    CUS_CSI_CLK_DISABLE = -1,
    CUS_CSI_CLK_108M = 0,
    CUS_CSI_CLK_86M = 1,
    CUS_CSI_CLK_144M = 2,
    CUS_CSI_CLK_172M = 3,
    CUS_CSI_CLK_216M = 4,
    CUS_CSI_CLK_288M = 5,
    CUS_CSI_CLK_40M = 6,
    CUS_CSI_CLK_24M = 7,
    CUS_CSI_CLK_12M = 8,
    CUS_CSI_CLK_123M = 9,
    CUS_CSI_CLK_320M = 10,
    CUS_CSI_CLK_384M = 11,
    CUS_CSI_CLK_432M = 12,
} CUS_CSI_CLK;

typedef enum
{
    PACKET_HEADER_EDGE1 = 0,
    PACKET_HEADER_EDGE2 = 1,
    PACKET_HEADER_EDGE3 = 2,
    PACKET_FOOTER_EDGE = 3,
} CUS_CSI_VC_HS_MODE;

typedef enum
{
    CUS_HDR_MODE_NONE = 0,
    CUS_HDR_MODE_SONY_DOL = 1,
    CUS_HDR_MODE_DCG = 2,
    CUS_HDR_MODE_EMBEDDED_RAW8 = 3,
    CUS_HDR_MODE_EMBEDDED_RAW10 = 4,
    CUS_HDR_MODE_EMBEDDED_RAW12 = 5,
    CUS_HDR_MODE_EMBEDDED_RAW14 = 6,
    CUS_HDR_MODE_EMBEDDED_RAW16 = 7,
    CUS_HDR_MODE_LI = 8,
    CUS_HDR_MODE_MULTI_VC = 9,
} CUS_HDR_MODE;

typedef enum
{
    CUS_IRLED_EVT_FRM_LINE_CNT = 0,
    CUS_IRLED_EVT_FRMST = 1,
    CUS_IRLED_EVT_FRMEND = 2,
    CUS_IRLED_EVT_MAX = 3,
} CUS_IRLED_EVT_TYPE;

typedef struct
{
    u8 bOutputInvert;
    CUS_IRLED_EVT_TYPE StartEvtType;
    CUS_IRLED_EVT_TYPE EndEvtType;
    u16 nStartLine;
    u16 nEndLine;
    u8 nStartFrm;
    u8 nEndFrm;
} CUS_IRLED_EVT_CFG;

typedef struct
{
    u32 nStartDelay;
    u32 nEndDelay;
} CUS_IRLED_DELAY_CFG;

typedef enum
{
    CUS_LVDS_CTRL_ID_INIT = 0,
    CUS_LVDS_CTRL_ID_DEINIT = 1,
    CUS_LVDS_CTRL_ID_SET_CLK = 2,
    CUS_LVDS_CTRL_ID_SET_NUM_VC = 3,
    CUS_LVDS_CTRL_ID_SET_LANE = 4,
    CUS_LVDS_CTRL_ID_SET_BPP = 5,
    CUS_LVDS_CTRL_ID_SET_SYNC_CODE = 6,
    CUS_LVDS_CTRL_ID_SET_L0_2LANE_SEL = 7,
    CUS_LVDS_CTRL_ID_SET_L1_2LANE_SEL = 8,
    CUS_LVDS_CTRL_ID_SET_2LANE_PN_SWAP = 9,
    CUS_LVDS_CTRL_ID_SET_L0_4LANE_SEL = 10,
    CUS_LVDS_CTRL_ID_SET_L1_4LANE_SEL = 11,
    CUS_LVDS_CTRL_ID_SET_4LANE_PN_SWAP = 12,
    CUS_LVDS_CTRL_ID_SET_L0_8LANE_SEL = 13,
    CUS_LVDS_CTRL_ID_SET_L1_8LANE_SEL = 14,
    CUS_LVDS_CTRL_ID_SET_8LANE_PN_SWAP = 15,
    CUS_LVDS_CTRL_ID_SET_L0_16LANE_SEL = 16,
    CUS_LVDS_CTRL_ID_SET_L1_16LANE_SEL = 17,
    CUS_LVDS_CTRL_ID_SET_16LANE_PN_SWAP = 18,
    CUS_LVDS_CTRL_ID_MAX = 19,
} CUS_LVDS_CTRL_ID_e;

typedef struct
{
    u8 uVc;
    u16 uValidSav;
    u16 uValidEav;
    u16 uInvalidSav;
    u16 uInvalidEav;
    u16 uMask;
} CUS_LVDS_MODE0_SYNC_CODE_PARAM_t;

typedef struct
{
    u8 uVc;
    u16 uSol;
    u16 uEol;
    u16 uSof;
    u16 uEof;
    u16 uMask;
} CUS_LVDS_MODE1_SYNC_CODE_PARAM_t;

typedef enum
{
    CUS_SLAVE_MODE_CTRL_ID_INIT = 0,
    CUS_SLAVE_MODE_CTRL_ID_DEINIT = 1,
    CUS_SLAVE_MODE_CTRL_ID_ENABLE_XVS = 2,
    CUS_SLAVE_MODE_CTRL_ID_ENABLE_XHS = 3,
} CUS_SLAVE_MODE_CTRL_ID_e;

typedef struct
{
    u32 uLoSt;
    u32 uLoEnd;
    u32 uPeriod;
    u32 uParam;
} CUS_SSM_TIMING_CFG;

typedef struct
{
    CUS_MCLK_FREQ eSrcSck;
    CUS_CLK_POL ePolHsync;
    CUS_CLK_POL ePolVsync;
    u32 uHsyncStartT;
    u32 uHsyncEndT;
    u32 uHsyncPeriod;
    u32 uVsyncStartT;
    u32 uVsyncPeriod;
    u32 uXTrigPeriod;
} CUS_SLAVE_MODE_ATTR_t;

struct __ISensorIfAPI
{
    version_info version __attribute__((aligned(1)));
    void *pdata;
    int (*PowerOff)(u32, CUS_CLK_POL);
    int (*Reset)(u32, CUS_CLK_POL);
    int (*MCLK)(u32, u8, CUS_MCLK_FREQ);
    int (*SetIOPad)(u32, CUS_SENIF_BUS, u32);
    int (*SetCSI_Clk)(u32, CUS_CSI_CLK);
    int (*SetCSI_Lane)(u32, u16, u8);
    int (*SetCSI_LongPacketType)(u32, u16, u16, u16);
    int (*SetCSI_VC0HSmode)(CUS_CSI_VC_HS_MODE);
    int (*SetCSI_clk_data_skip)(u32, u8, u8);
    int (*SetCSI_hdr_mode)(u32, CUS_HDR_MODE, u8);
    int (*SetCSI_yuv_order_swap)(u32, u8);
    int (*SetCSI_User_def)(u32, u8, u8);
    int (*SetSkipFrame)(u32, u32, u32);
    int (*IrLed_SetTriggerType)(u32, CUS_IRLED_EVT_CFG *);
    int (*IrLed_SetIRLedDelay)(u32, CUS_IRLED_DELAY_CFG *);
    int (*SetLVDS_Clk)(u32, CUS_CSI_CLK);
    int (*SetLVDS_Lane)(u32, u16, u8);
    int (*SetLVDS_NumVC)(u32, u8);
    int (*SetLVDS_SyncCode)(u32, u8, u16, u16, u16, u16, u16);
    int (*SetLVDS_BitPerPixel)(u32, u8);
    int (*SetLVDS_Init)(u32, u16);
    int (*SetLVDS_Deinit)(u32);
    s32 (*SetSSM_Init)(u32, u32, CUS_SSM_TIMING_CFG *, CUS_SSM_TIMING_CFG *);
    s32 (*SetSSM_Deinit)(u32);
    s32 (*SetSSM_EnableXvs)(u32, u8);
    s32 (*LvdsCtrl)(u32, CUS_LVDS_CTRL_ID_e, void *);
    s32 (*SlaveModeCtrl)(u32, CUS_SLAVE_MODE_CTRL_ID_e, void *);
} __attribute__((aligned(4)));

typedef struct __ISensorIfAPI ISensorIfAPI;

typedef union
{
    struct
    {
        u32 parallel_reserved;
    } attr_parallel;
    struct
    {
        u32 mipi_lane_num;
        u32 mipi_data_format;
        u32 mipi_yuv_order;
        u32 mipi_hsync_mode;
        u32 mipi_sampling_delay;
        CUS_HDR_MODE mipi_hdr_mode;
        u32 mipi_hdr_virtual_channel_num;
    } attr_mipi;
    struct
    {
        u32 bt656_total_ch;
        u32 bt656_cur_ch;
        u32 bt656_ch_det_en;
        CUS_VIF_BT656_CHANNEL_SELECT bt656_ch_det_sel;
        u32 bt656_bit_swap;
        u32 bt656_8bit_mode;
        CUS_VIF_BT656_VSYNC_DELAY bt656_vsync_delay;
        u32 bt656_hsync_inv;
        u32 bt656_vsync_inv;
        u32 bt656_clamp_en;
        CUS_BT656_ClkEdge_e bt656_clkedge;
    } attr_bt656;
    struct
    {
        u32 lvds_lane_num;
        u32 lvds_data_format;
        u32 lvds_yuv_order;
        u32 lvds_hsync_mode;
        u32 lvds_sampling_delay;
        CUS_HDR_MODE lvds_hdr_mode;
        u32 lvds_hdr_virtual_channel_num;
        union
        {
            CUS_LVDS_MODE0_SYNC_CODE_PARAM_t sync_code_mode0[4];
            CUS_LVDS_MODE1_SYNC_CODE_PARAM_t sync_code_mode1[4];
        };
    } attr_lvds;
} InterfaceAttr_u;

struct __ms_cus_sensor
{
    version_info version __attribute__((aligned(1)));
    char model_id[32];
    void *sen_handle;
    void *private_data;
    app_i2c_cfg i2c_cfg __attribute__((aligned(1)));
    i2c_handle_t *i2c_bus;
    app_spi_cfg spi_cfg __attribute__((aligned(1)));
    spi_handle_t *spi_bus;
    ISensorIfAPI *sensor_if_api;
    int ae_gain_delay;
    int ae_shutter_delay;
    int ae_gain_ctrl_num;
    int ae_shutter_ctrl_num;
    CUS_CLK_POL reset_POLARITY;
    CUS_CLK_POL pwdn_POLARITY;
    CUS_CLK_POL VSYNC_POLARITY;
    CUS_CLK_POL HSYNC_POLARITY;
    CUS_CLK_POL PCLK_POLARITY;
    CUS_CAMSENSOR_ISPTYPE isp_type;
    CUS_SEN_BAYER bayer_id;
    CUS_SEN_RGBIR RGBIR_id;
    CUS_SENIF_BUS sif_bus;
    CUS_DATAPRECISION data_prec;
    CUS_SEN_FMT_CONV_MODE data_mode;
    CUS_CAMSENSOR_ORIT orient;
    CUS_SENSOR_PAD_GROUP snr_pad_group;
    cus_camsensor_res_list video_res_supported __attribute__((aligned(4)));
    InterfaceAttr_u interface_attr;
    CUS_SLAVE_MODE_ATTR_t slave_mode_attr;
    u32 mclk;
    u32 sat_mingain;
    u32 nPixelSize;
    u32 CurTotalVertLine;
    u8 bChangeVTS;
    int (*pCus_sensor_poweron)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_poweroff)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_init)(struct __ms_cus_sensor *);
    int (*pCus_sensor_post_init)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_release)(struct __ms_cus_sensor *);
    int (*pCus_sensor_SetPatternMode)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_GetSensorID)(struct __ms_cus_sensor *, u32 *);
    int (*pCus_sensor_GetVideoRes)(struct __ms_cus_sensor *, u32, cus_camsensor_res **);
    int (*pCus_sensor_GetCurVideoRes)(struct __ms_cus_sensor *, u32 *, cus_camsensor_res **);
    int (*pCus_sensor_SetVideoRes)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_GetOrien)(struct __ms_cus_sensor *, CUS_CAMSENSOR_ORIT *);
    int (*pCus_sensor_SetOrien)(struct __ms_cus_sensor *, CUS_CAMSENSOR_ORIT);
    int (*pCus_sensor_GetSensorCap)(struct __ms_cus_sensor *, CUS_CAMSENSOR_CAP *);
    int (*pCus_sensor_AEStatusNotify)(struct __ms_cus_sensor *, CUS_CAMSENSOR_AE_STATUS_NOTIFY);
    int (*pCus_sensor_GetAEUSecs)(struct __ms_cus_sensor *, u32 *);
    int (*pCus_sensor_SetAEUSecs)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_GetAEGain)(struct __ms_cus_sensor *, u32 *);
    int (*pCus_sensor_SetAEGain)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_GetAEMinMaxUSecs)(struct __ms_cus_sensor *, u32 *, u32 *);
    int (*pCus_sensor_GetAEMinMaxGain)(struct __ms_cus_sensor *, u32 *, u32 *);
    int (*pCus_sensor_GetFPS)(struct __ms_cus_sensor *);
    int (*pCus_sensor_SetFPS)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_SetAEGain_cal)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_setCaliData_gain_linearity)(struct __ms_cus_sensor *, CUS_GAIN_GAP_ARRAY *, u32);
    int (*pCus_sensor_GetShutterInfo)(struct __ms_cus_sensor *, CUS_SHUTTER_INFO *);
    int (*pCus_sensor_GetVideoResNum)(struct __ms_cus_sensor *, u32 *);
    int (*pCus_sensor_CustDefineFunction)(struct __ms_cus_sensor *, u32, void *);
    int (*pCus_sensor_GetSrcType)(struct __ms_cus_sensor *, u32, CUS_SNR_ANADEC_SRC_TYPE *);
    int (*pCus_sensor_GetSrcAttr)(struct __ms_cus_sensor *, u32, CUS_SNR_Anadec_SrcAttr_t *);
    int (*pCus_sensor_SetSrcAttr)(struct __ms_cus_sensor *, u32, CUS_SNR_Anadec_SrcAttr_t *);
    u32 (*pCus_sensor_TryAEGain)(struct __ms_cus_sensor *, u32);
    u32 (*pCus_sensor_TryAEShutter)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_SwitchgSensorId)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_GetCurSwtichSensorId)(struct __ms_cus_sensor *, u32 *);
} __attribute__((aligned(4)));

typedef struct __ms_cus_sensor ms_cus_sensor;

typedef int (*SensorInitHandle)(ms_cus_sensor *);

#endif
