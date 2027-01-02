#ifndef _DRV_MS_CUS_SENSOR_H_
#define _DRV_MS_CUS_SENSOR_H_

#include "isp_i2c_api.h"
#include "MsTypes.h"

struct __ms_cus_sensor;

struct _cus_camsensor_res
{
    u32 width;
    u32 height;
    u32 max_fps;
    u32 min_fps;
};

typedef struct _cus_camsensor_res cus_camsensor_res;
struct _cus_camsensor_res_list
{
    u32 num_res;
    cus_camsensor_res res[6];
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
    CUS_RGBIR_R0 = 0,
    CUS_RGBIR_G0 = 1,
    CUS_RGBIR_B0 = 2,
    CUS_RGBIR_G1 = 3,
    CUS_RGBIR_G2 = 4,
    CUS_RGBIR_I0 = 5,
    CUS_RGBIR_G3 = 6,
    CUS_RGBIR_I1 = 7,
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
    CUS_DATAPRECISION_12 = 2,
    CUS_DATAPRECISION_16 = 3,
} CUS_DATAPRECISION;

typedef enum
{
    CUS_SENIF_BUS_PARL = 0,
    CUS_SENIF_BUS_MIPI = 1,
} CUS_SENIF_BUS;

typedef enum
{
    CUS_CLK_POL_POS = 0,
    CUS_CLK_POL_NEG = 1,
} CUS_CLK_POL;

typedef enum
{
    CUS_CMU_CLK_5P4M = 0,
    CUS_CMU_CLK_12M = 1,
    CUS_CMU_CLK_21P6M = 2,
    CUS_CMU_CLK_27M = 3,
    CUS_CMU_CLK_36M = 4,
    CUS_CMU_CLK_43P2M = 5,
    CUS_CMU_CLK_54M = 6,
    CUS_CMU_CLK_61P7M = 7,
    CUS_CMU_CLK_ISP_MAX = 128,
    CUS_CMU_SCL_CLK_36M = 129,
    CUS_CMU_SCL_CLK_27M = 130,
    CUS_CMU_SCL_CLK_37P125M = 131,
    CUS_CMU_SCL_CLK_33M = 132,
    CUS_CMU_SCL_CLK_34M = 133,
    CUS_CMU_SCL_CLK_36P125M = 134,
    CUS_CMU_SCL_CLK_21P6M = 135,
} CUS_MCLK_FREQ;

typedef enum
{
    CUS_PCLK_OFF = 0,
    CUS_PCLK_SR_PAD = 1,
    CUS_PCLK_MIPI_TOP = 2,
    CUS_PCLK_40HZ = 3,
    CUS_PCLK_86HZ = 4,
} CUS_PCLK_SOURCE;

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
    unsigned char RunLength;
    unsigned char Orders[16];
    unsigned char CurTaskType;
} CUS_INT_TASK_ORDER;

typedef struct
{
    u32 length;
    u32 max;
    u32 min;
    u32 step;
} CUS_SHUTTER_INFO;

typedef enum
{
    CUS_CSI_CLK_DISABLE = 0,
    CUS_CSI_CLK_108M = 1,
    CUS_CSI_CLK_86M = 2,
    CUS_CSI_CLK_144M = 3,
    CUS_CSI_CLK_172M = 4,
    CUS_CSI_CLK_216M = 5,
    CUS_CSI_CLK_288M = 6,
} CUS_CSI_CLK;

typedef enum
{
    CUS_SR_PAD_CFG_1 = 1,
    CUS_SR_PAD_CFG_MIPI = 1,
    CUS_SR_PAD_CFG_2 = 2,
    CUS_SR_PAD_CFG_3 = 3,
    CUS_SR_PAD_CFG_10BITS = 4,
    CUS_SR_PAD_CFG_4 = 4,
    CUS_SR_PAD_CFG_12BITS = 5,
    CUS_SR_PAD_CFG_5 = 5,
    CUS_SR_PAD_CFG_6 = 6,
} CUS_SR_PAD_CFG;

typedef enum
{
    PACKET_HEADER_EDGE1 = 0,
    PACKET_HEADER_EDGE2 = 1,
    PACKET_HEADER_EDGE3 = 2,
    PACKET_FOOTER_EDGE = 3,
} CUS_CSI_VC_HS_MODE;

struct __ISensorIfAPI
{
    void *pdata;
    int (*PowerOff)(struct __ms_cus_sensor *, int, CUS_CLK_POL);
    int (*Reset)(struct __ms_cus_sensor *, int, CUS_CLK_POL);
    int (*MCLK)(struct __ms_cus_sensor *, u8, CUS_MCLK_FREQ);
    int (*PCLK)(struct __ms_cus_sensor *, CUS_PCLK_SOURCE);
    int (*HsyncPol)(struct __ms_cus_sensor *, CUS_CLK_POL);
    int (*VsyncPol)(struct __ms_cus_sensor *, CUS_CLK_POL);
    int (*ClkPol)(struct __ms_cus_sensor *, CUS_CLK_POL);
    int (*BayerFmt)(struct __ms_cus_sensor *, CUS_SEN_BAYER);
    int (*FmtConv)(struct __ms_cus_sensor *, CUS_SEN_FMT_CONV_MODE);
    int (*DataBus)(struct __ms_cus_sensor *, CUS_SENIF_BUS);
    int (*DataPrecision)(struct __ms_cus_sensor *, CUS_DATAPRECISION);
    int (*WaitVStart)(struct __ms_cus_sensor *, int);
    int (*WaitVEnd)(struct __ms_cus_sensor *, int);
    int (*Set3ATaskOrder)(struct __ms_cus_sensor *, CUS_INT_TASK_ORDER);
    int (*SetIOPad)(struct __ms_cus_sensor *, CUS_SR_PAD_CFG);
    int (*SetCSI_Clk)(struct __ms_cus_sensor *, CUS_CSI_CLK);
    int (*SetCSI_Lane)(struct __ms_cus_sensor *, int);
    int (*SetCSI_LongPacketType)(struct __ms_cus_sensor *, u64);
    int (*SetCSI_VC0HSmode)(struct __ms_cus_sensor *, CUS_CSI_VC_HS_MODE);
    int (*SetCSI_clk_data_skip)(struct __ms_cus_sensor *, u8, u8);
    int (*RGBIRFmt)(struct __ms_cus_sensor *, CUS_SEN_RGBIR);
};

typedef struct __ISensorIfAPI ISensorIfAPI;
struct __ISensorIfAPI2
{
    void *pdata;
    int (*PowerOff)(struct __ms_cus_sensor *, int, CUS_CLK_POL);
    int (*Reset)(struct __ms_cus_sensor *, int, CUS_CLK_POL);
    int (*MCLK)(struct __ms_cus_sensor *, u8, CUS_MCLK_FREQ);
    int (*PCLK)(struct __ms_cus_sensor *, CUS_PCLK_SOURCE);
    int (*HsyncPol)(struct __ms_cus_sensor *, CUS_CLK_POL);
    int (*VsyncPol)(struct __ms_cus_sensor *, CUS_CLK_POL);
    int (*ClkPol)(struct __ms_cus_sensor *, CUS_CLK_POL);
    int (*BayerFmt)(struct __ms_cus_sensor *, CUS_SEN_BAYER);
    int (*FmtConv)(struct __ms_cus_sensor *, CUS_SEN_FMT_CONV_MODE);
    int (*DataBus)(struct __ms_cus_sensor *, CUS_SENIF_BUS);
    int (*DataPrecision)(struct __ms_cus_sensor *, CUS_DATAPRECISION);
    int (*WaitVStart)(struct __ms_cus_sensor *, int);
    int (*WaitVEnd)(struct __ms_cus_sensor *, int);
    int (*Set3ATaskOrder)(struct __ms_cus_sensor *, CUS_INT_TASK_ORDER);
    int (*SetIOPad)(struct __ms_cus_sensor *, CUS_SR_PAD_CFG);
    int (*SetCSI_Clk)(struct __ms_cus_sensor *, CUS_CSI_CLK);
    int (*SetCSI_Lane)(struct __ms_cus_sensor *, int);
    int (*SetCSI_LongPacketType)(struct __ms_cus_sensor *, u64);
    int (*SetCSI_VC0HSmode)(struct __ms_cus_sensor *, CUS_CSI_VC_HS_MODE);
    int (*SetCSI_clk_data_skip)(struct __ms_cus_sensor *, u8, u8);
    int (*RGBIRFmt)(struct __ms_cus_sensor *, CUS_SEN_RGBIR);
    int (*SetSkipFrame)(struct __ms_cus_sensor *, int);
};

typedef struct __ISensorIfAPI2 ISensorIfAPI2;
struct __ms_cus_sensor
{
    short lib_idx;
    char model_id[32];
    void *sen_handle;
    void *private_data;
    app_i2c_cfg i2c_cfg;
    i2c_handle_t *i2c_bus;
    ISensorIfAPI sensor_if_api;
    int ae_gain_delay;
    int ae_shutter_delay;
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
    CUS_MCLK_FREQ mclk;
    u16 mipi_sampling_delay;
    cus_camsensor_res_list video_res_supported;
    u32 sat_mingain;
    int (*pCus_sensor_poweron)(struct __ms_cus_sensor *);
    int (*pCus_sensor_poweroff)(struct __ms_cus_sensor *);
    int (*pCus_sensor_init)(struct __ms_cus_sensor *);
    int (*pCus_sensor_release)(struct __ms_cus_sensor *);
    int (*pCus_sensor_suspend)(struct __ms_cus_sensor *);
    int (*pCus_sensor_resume)(struct __ms_cus_sensor *);
    int (*pCus_sensor_SetPatternMode)(struct __ms_cus_sensor *, u32);
    int (*pCus_sensor_GetSensorID)(struct __ms_cus_sensor *, u32 *);
    int (*pCus_sensor_GetVideoRes)(struct __ms_cus_sensor *, cus_camsensor_res **);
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
    ISensorIfAPI2 *sensor_if_api2;
    int (*pCus_sensor_CustDefineFunction)(struct __ms_cus_sensor *, u32, void *);
};

typedef struct __ms_cus_sensor ms_cus_sensor;

#endif
