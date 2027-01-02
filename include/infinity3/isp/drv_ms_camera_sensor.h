#ifndef _DRV_MS_CAMERA_SENSOR_H_
#define _DRV_MS_CAMERA_SENSOR_H_

typedef struct __camsensor_handle_t camsensor_handle_t;

#include "isp_i2c_api.h"
#include "drv_ms_isp_hal.h"
#include "drv_ms_isp_general.h"
#include "drv_ms_cus_sensor.h"
#include "drv_ms_clkpad.h"
#include "drv_cam_iq.h"
#include "drv_cam_autowhitebalance.h"
#include "drv_cam_autofocus.h"
#include "drv_cam_autoexposure.h"
#include "MsTypes.h"

struct __camsensor_handle_t;
struct __iq_handle_t;

typedef enum
{
    CAMSENSOR_ISP_SOC = 0,
    CAMSENSOR_ISP_EXT = 1,
} CAMSENSOR_ISPTYPE;

typedef enum
{
    CAMSENSOR_ORIT_M0F0 = 0,
    CAMSENSOR_ORIT_M1F0 = 1,
    CAMSENSOR_ORIT_M0F1 = 2,
    CAMSENSOR_ORIT_M1F1 = 3,
} CAMSENSOR_ORIT;

enum AntiFlicker
{
    AntiFlicker_50Hz = 0,
    AntiFlicker_60Hz = 1,
    AntiFlicker_Disabled = 2,
};

typedef enum AntiFlicker CameraAntiFlicker_e;
typedef struct
{
    u32 r_gain;
    u32 g_gain;
    u32 b_gain;
} awb_rgb_gain_t;

struct camsensor_cfg_
{
    app_i2c_cfg i2c_cfg;
    u32 reset_POLARITY;
    u32 pwdn_POLARITY;
    u32 reset_delay;
    ISP_SR_PWDN pwdn_ch;
    ISP_SR_RST rst_ch;
    u32 Srif_VSYNC_POLARITY;
    u32 Srif_HSYNC_POLARITY;
    u32 Srif_PCLK_POLARITY;
    u32 mclk_prev;
    u32 mclk_cap;
    u32 mclk_zoom;
    u32 Sensor_IDaddress_L;
    u32 Sensor_ID_L;
    u32 Sensor_IDaddress_H;
    u32 Sensor_ID_H;
    u32 sensor_ID_page_enable;
    u32 Preview_Cap_factor;
    u32 Preview_CapZoom_factor;
    u32 SENSOR_WIDTH;
    u32 SENSOR_HEIGHT;
    u32 PREVIEW_WIDTH;
    u32 PREVIEW_HEIGHT;
    u32 ae_gain_delay;
    u32 ae_shutter_delay;
    AE_SCENE ae_scene;
    AE_BANDING ae_banding;
    awb_rgb_gain_t prev_rgb_gain;
    u32 awb_converge_th;
    u32 cam_preview_fps;
    u32 video_fps;
};

typedef struct camsensor_cfg_ camsensor_cfg;
typedef struct
{
    u32 width;
    u32 height;
    u32 max_fps;
    u32 min_fps;
} camsensor_res;

typedef struct
{
    u32 version;
    u32 aaa_cap;
    u32 ae_mode;
    u32 ae_iso;
    u32 ae_scene;
    u32 awb_mode;
    u32 awb_scene;
    u32 af_mode;
    u32 af_scene;
    u32 focal_length;
    float h_viewangle;
    float v_viewangle;
} CAMSENSOR_CAP;

typedef int (*camsensor_testpin)(struct __camsensor_handle_t *);
typedef int (*camsensor_init)(struct __camsensor_handle_t *);
typedef int (*camsensor_poweron)(struct __camsensor_handle_t *);
typedef int (*camsensor_poweroff)(struct __camsensor_handle_t *);
typedef int (*camsensor_suspend)(struct __camsensor_handle_t *);
typedef int (*camsensor_resume)(struct __camsensor_handle_t *);
typedef int (*camsensor_cleanup)(struct __camsensor_handle_t *);
typedef int (*camsensor_GetSenosrID)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_GetVideoResCap)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_GetVideoRes)(struct __camsensor_handle_t *, const camsensor_res **);
typedef int (*camsensor_SetVideoRes)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_GetOrien)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_SetOrien)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_RegIQHandle)(struct __camsensor_handle_t *, struct __iq_handle_t *);
typedef int (*camsensor_UnRegIQHandle)(struct __camsensor_handle_t *);
typedef int (*camsensor_GetSensorCap)(struct __camsensor_handle_t *, CAMSENSOR_CAP *);
typedef int (*camsensor_GetBaseShutter)(struct __camsensor_handle_t *, AE_BS *);
typedef int (*camsensor_SetBaseShutter)(struct __camsensor_handle_t *, AE_BS);
typedef int (*camsensor_GetAEShutter)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_SetAEShutter)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_GetAEUSecs)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_SetAEUSecs)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_GetAEMinMaxUSecs)(struct __camsensor_handle_t *, u32 *, u32 *);
typedef int (*camsensor_GetAEGain)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_SetAEGain_cal)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_SetAEGain)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_GetAEMinMaxGain)(struct __camsensor_handle_t *, u32 *, u32 *);
typedef u32 (*camsensor_GetFPS)(struct __camsensor_handle_t *, int);
typedef int (*camsensor_SetFPS)(struct __camsensor_handle_t *, int, u32);
typedef int (*camsensor_SetWBGain)(struct __camsensor_handle_t *, AWB_GAIN);
typedef int (*camsensor_GetWBGain)(struct __camsensor_handle_t *, AWB_GAIN *);
typedef int (*camsensor_SetWBOffset)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_GetWBOffset)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_GetIQGain)(struct __camsensor_handle_t *, u32 *);
typedef enum
{
    CUS_AF_SCENE_NORMAL = 0,
    CUS_AF_SCENE_MACRO = 1,
    CUS_AF_SCENE_PORTRAIT = 2,
    CUS_AF_SCENE_TEXT = 3,
} CUS_AF_SCENE;

typedef int (*camsensorSoc_AFEnable)(struct __camsensor_handle_t *, bool);
typedef int (*camsensorSoc_SetAFWin)(struct __camsensor_handle_t *, AF_STAT_WIN);
typedef int (*camsensorSoc_SetAFRange)(struct __camsensor_handle_t *, AF_RANGE);
typedef int (*camsensorSoc_SetAFMode)(struct __camsensor_handle_t *, AF_MODE);
typedef int (*camsensorSoc_GetAFSceneMode)(struct __camsensor_handle_t *, CUS_AF_SCENE *);
typedef int (*camsensorSoc_SetAFSceneMode)(struct __camsensor_handle_t *, CUS_AF_SCENE);
typedef int (*camsensorSoc_SetAFPos)(struct __camsensor_handle_t *, u32);
typedef int (*camsensorSoc_GetAFValue)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensorSoc_GetAFStatus)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensorSoc_SetAFStart)(struct __camsensor_handle_t *);
typedef int (*camsensorSoc_SetAFStop)(struct __camsensor_handle_t *);
typedef int (*camsensorSoc_GetAFFocalLength)(struct __camsensor_handle_t *, u32 *);
typedef int (*camsensor_setCaliData_mingain)(struct __camsensor_handle_t *, u32);
typedef int (*camsensor_setCaliData_gain_linearity)(struct __camsensor_handle_t *, CUS_GAIN_GAP_ARRAY *, u32);
struct _camisp_cfg_
{
    CAMSENSOR_ISPTYPE isp_type;
    ISP_DATAPRECISION data_prec;
    SENIF_BUS sif_bus;
    CAMSENSOR_ORIT orientation;
    u16 mipi_sampling_delay;
    CameraAntiFlicker_e AntiFlicker;
};

typedef struct _camisp_cfg_ camisp_cfg;
typedef struct
{
    camsensor_testpin sen_testpin;
    camsensor_init sen_init;
    camsensor_poweron sen_poweron;
    camsensor_poweroff sen_poweroff;
    camsensor_suspend sen_suspend;
    camsensor_resume sen_resume;
    camsensor_cleanup sen_cleanup;
    camsensor_GetVideoResCap sen_GetVideoResCap;
    camsensor_GetVideoRes sen_GetVideoRes;
    camsensor_SetVideoRes sen_SetVideoRes;
    camsensor_GetOrien sen_GetOrien;
    camsensor_SetOrien sen_SetOrien;
    camsensor_GetSenosrID sen_GetSensorID;
    camsensor_GetSensorCap sen_GetSensorCap;
    int (*sen_SetPattern)(struct __camsensor_handle_t *, u32);
    camsensor_GetBaseShutter sen_GetBaseShutter;
    camsensor_SetBaseShutter sen_SetBaseShutter;
    camsensor_GetAEShutter sen_GetAEShutter;
    camsensor_SetAEShutter sen_SetAEShutter;
    int (*sen_AEStatusNotify)(struct __camsensor_handle_t *, u32);
    camsensor_GetAEUSecs sen_GetAEUSecs;
    camsensor_SetAEUSecs sen_SetAEUSecs;
    camsensor_GetAEMinMaxUSecs sen_GetAEMinMaxUSecs;
    camsensor_GetAEGain sen_GetAEGain;
    camsensor_SetAEGain_cal sen_SetAEGain_cal;
    camsensor_SetAEGain sen_SetAEGain;
    camsensor_GetAEMinMaxGain sen_GetAEMinMaxGain;
    camsensor_GetFPS sen_GetFPS;
    camsensor_SetFPS sen_SetFPS;
    camsensor_SetWBGain sen_SetWBGain;
    camsensor_GetWBGain sen_GetWBGain;
    camsensor_SetWBOffset sen_SetWBOffset;
    camsensor_GetWBOffset sen_GetWBOffset;
    camsensor_RegIQHandle sen_RegIQHandle;
    camsensor_UnRegIQHandle sen_UnRegIQHandle;
    camsensor_GetIQGain sen_GetIQGain;
    camsensorSoc_AFEnable senTbl_AFEnable;
    camsensorSoc_SetAFWin senTbl_SetAFWin;
    camsensorSoc_SetAFMode senTbl_SetAFMode;
    camsensorSoc_SetAFRange senTbl_SetAFRange;
    camsensorSoc_GetAFSceneMode senTbl_GetAFSceneMode;
    camsensorSoc_SetAFSceneMode senTbl_SetAFSceneMode;
    camsensorSoc_SetAFPos senTbl_SetAFPos;
    camsensorSoc_GetAFValue senTbl_GetAFValue;
    camsensorSoc_GetAFStatus senTbl_GetAFStatus;
    camsensorSoc_SetAFStart senTbl_SetAFStart;
    camsensorSoc_SetAFStop senTbl_SetAFStop;
    camsensorSoc_GetAFFocalLength senTbl_GetAFFocalLength;
    camsensor_setCaliData_mingain sen_setCaliData_mingain;
    camsensor_setCaliData_gain_linearity sen_setCaliData_gain_linearity;
    int (*sen_GetShutterInfo)(struct __camsensor_handle_t *, CUS_SHUTTER_INFO *);
    int (*sen_CustDefineFunction)(struct __camsensor_handle_t *, u32, void *);
} camsensor_ctl;

struct __camsensor_handle_t
{
    int version;
    char *name;
    struct __ms_cus_sensor sensor_drv_instance;
    struct __ms_cus_sensor *cus_sensor_handle;
    CAMSENSOR_ISPTYPE isp_type;
    SEN_BAYER bayer_id;
    SEN_RGBIR RGBIR_id;
    camsensor_cfg sen_cfg;
    camisp_cfg isp_cfg;
    camsensor_ctl sen_ctl;
    i2c_handle_t *bus;
    isp_hal_handle_t *isp;
    struct __iq_handle_t *iqhandle;
    void *private_data;
    void *dl_handle;
    u32 f_number;
    u8 mirror_start_status;
    u8 flip_start_status;
    u16 raw_crop_start_x;
    u16 raw_crop_start_y;
    u32 mclk;
    u32 isp_clk;
    u32 sensor_io_pad;
};

int camsensor_release(camsensor_handle_t *);
int camsensor_probe(camsensor_handle_t **, i2c_handle_t *, isp_hal_handle_t *);

#endif
