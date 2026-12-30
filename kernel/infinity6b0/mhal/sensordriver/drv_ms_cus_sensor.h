#ifndef _DRIVER_SENSORDRIVER_DRV_PUB_DRV_MS_CUS_SENSOR_H_
#define _DRIVER_SENSORDRIVER_DRV_PUB_DRV_MS_CUS_SENSOR_H_

#include "sensor_i2c_api.h"

struct _cus_camsensor_res
{
    unsigned int width;
    unsigned int height;
    unsigned int max_fps;
    unsigned int min_fps;
    unsigned int crop_start_x;
    unsigned int crop_start_y;
    unsigned int nOutputWidth;
    unsigned int nOutputHeight;
    char strResDesc[32];
};

typedef struct _cus_camsensor_res cus_camsensor_res;

struct _cus_camsensor_res_list
{
    unsigned int num_res;
    unsigned int ulcur_res;
    cus_camsensor_res res[12];
};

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
    CUS_SENSOR_PAD_GROUP_A = 0,
    CUS_SENSOR_PAD_GROUP_B = 1,
    CUS_SENSOR_PAD_GROUP_C = 2,
    CUS_SENSOR_PAD_GROUP_D = 3,
} CUS_SENSOR_PAD_GROUP;

typedef enum
{
    CUS_SENSOR_MASTER_MODE = 0,
    CUS_SENSOR_SLAVE_MODE = 1,
} CUS_SENSOR_MODE;

typedef struct
{
    unsigned int gain;
    unsigned int offset;
} CUS_GAIN_GAP_ARRAY;

typedef struct
{
    unsigned int length;
    unsigned int version;
} CUS_CAMSENSOR_CAP;

typedef struct
{
    unsigned int length;
    unsigned int max;
    unsigned int min;
    unsigned int step;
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
    CUS_HDR_MODE_EMBEDDED_RAW16 = 6,
    CUS_HDR_MODE_LI = 7,
    CUS_HDR_MODE_MULTI_VC = 8,
} CUS_HDR_MODE;

struct __ISensorIfAPI
{
    version_info version;
    void *pdata;
    int (*PowerOff)(unsigned int, CUS_CLK_POL);
    int (*Reset)(unsigned int, CUS_CLK_POL);
    int (*MCLK)(unsigned int, unsigned char, CUS_MCLK_FREQ);
    int (*QueryMCLK)(unsigned int, CUS_MCLK_FREQ);
    int (*QueryLaneNum)(unsigned int, unsigned char *);
    int (*SetIOPad)(unsigned int, CUS_SENIF_BUS, unsigned int);
    int (*SetCSI_Clk)(unsigned int, CUS_CSI_CLK);
    int (*SetCSI_Lane)(unsigned int, short unsigned int, unsigned char);
    int (*SetCSI_LongPacketType)(unsigned int, short unsigned int, short unsigned int, short unsigned int);
    int (*SetCSI_VC0HSmode)(CUS_CSI_VC_HS_MODE);
    int (*SetCSI_clk_data_skip)(unsigned int, unsigned char, unsigned char);
    int (*SetCSI_hdr_mode)(unsigned int, CUS_HDR_MODE, unsigned char);
    int (*SetSkipFrame)(unsigned int, unsigned int, unsigned int);
};

typedef struct __ISensorIfAPI ISensorIfAPI;

typedef union
{
    struct
    {
        unsigned int parallel_reserved;
    } attr_parallel;
    struct
    {
        unsigned int mipi_lane_num;
        unsigned int mipi_data_format;
        unsigned int mipi_yuv_order;
        unsigned int mipi_hsync_mode;
        unsigned int mipi_sampling_delay;
        CUS_HDR_MODE mipi_hdr_mode;
        unsigned int mipi_hdr_virtual_channel_num;
    } attr_mipi;
    struct
    {
        unsigned int bt656_total_ch;
        unsigned int bt656_cur_ch;
        unsigned int bt656_ch_det_en;
        CUS_VIF_BT656_CHANNEL_SELECT bt656_ch_det_sel;
        unsigned int bt656_bit_swap;
        unsigned int bt656_8bit_mode;
        CUS_VIF_BT656_VSYNC_DELAY bt656_vsync_delay;
        unsigned int bt656_hsync_inv;
        unsigned int bt656_vsync_inv;
        unsigned int bt656_clamp_en;
    } attr_bt656;
} InterfaceAttr_u;

struct __ms_cus_sensor
{
    version_info version;
    char model_id[32];
    void *sen_handle;
    void *private_data;
    void *slave_mode_set;
    app_i2c_cfg i2c_cfg;
    i2c_handle_t *i2c_bus;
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
    CUS_SENSOR_MODE snr_pad_mode;
    cus_camsensor_res_list video_res_supported;
    InterfaceAttr_u interface_attr;
    unsigned int mclk;
    unsigned int sat_mingain;
    unsigned int ir_only_fmt;
    int (*pCus_sensor_poweron)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_poweroff)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_init)(struct __ms_cus_sensor *);
    int (*pCus_sensor_post_init)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_release)(struct __ms_cus_sensor *);
    int (*pCus_sensor_suspend)(struct __ms_cus_sensor *);
    int (*pCus_sensor_resume)(struct __ms_cus_sensor *);
    int (*pCus_sensor_SetPatternMode)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_GetSensorID)(struct __ms_cus_sensor *, unsigned int *);
    int (*pCus_sensor_GetVideoRes)(struct __ms_cus_sensor *, unsigned int, cus_camsensor_res **);
    int (*pCus_sensor_GetCurVideoRes)(struct __ms_cus_sensor *, unsigned int *, cus_camsensor_res **);
    int (*pCus_sensor_SetVideoRes)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_GetOrien)(struct __ms_cus_sensor *, CUS_CAMSENSOR_ORIT *);
    int (*pCus_sensor_SetOrien)(struct __ms_cus_sensor *, CUS_CAMSENSOR_ORIT);
    int (*pCus_sensor_GetSensorCap)(struct __ms_cus_sensor *, CUS_CAMSENSOR_CAP *);
    int (*pCus_sensor_AEStatusNotify)(struct __ms_cus_sensor *, CUS_CAMSENSOR_AE_STATUS_NOTIFY);
    int (*pCus_sensor_GetAEUSecs)(struct __ms_cus_sensor *, unsigned int *);
    int (*pCus_sensor_SetAEUSecs)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_GetAEGain)(struct __ms_cus_sensor *, unsigned int *);
    int (*pCus_sensor_SetAEGain)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_GetAEMinMaxUSecs)(struct __ms_cus_sensor *, unsigned int *, unsigned int *);
    int (*pCus_sensor_GetAEMinMaxGain)(struct __ms_cus_sensor *, unsigned int *, unsigned int *);
    int (*pCus_sensor_GetFPS)(struct __ms_cus_sensor *);
    int (*pCus_sensor_SetFPS)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_SetAEGain_cal)(struct __ms_cus_sensor *, unsigned int);
    int (*pCus_sensor_setCaliData_gain_linearity)(struct __ms_cus_sensor *, CUS_GAIN_GAP_ARRAY *, unsigned int);
    int (*pCus_sensor_GetShutterInfo)(struct __ms_cus_sensor *, CUS_SHUTTER_INFO *);
    int (*pCus_sensor_GetVideoResNum)(struct __ms_cus_sensor *, unsigned int *);
    int (*pCus_sensor_CustDefineFunction)(struct __ms_cus_sensor *, unsigned int, void *);
    int (*pCus_sensor_GetSrcType)(struct __ms_cus_sensor *, unsigned int, CUS_SNR_ANADEC_SRC_TYPE *);
    unsigned int (*pCus_sensor_TryAEGain)(struct __ms_cus_sensor *, unsigned int);
    unsigned int (*pCus_sensor_TryAEShutter)(struct __ms_cus_sensor *, unsigned int);
};

typedef struct __ms_cus_sensor ms_cus_sensor;

typedef int (*SensorInitHandle)(ms_cus_sensor *);

#endif
