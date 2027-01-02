#ifndef _CUS_3A_MID_LAYER_H_
#define _CUS_3A_MID_LAYER_H_

#include "drv_ms_isp_hal.h"
#include "drv_ms_camera_sensor.h"
#include "drv_cam_autowhitebalance.h"
#include "drv_cam_autofocus.h"
#include "drv_cam_autoexposure.h"
#include "MsTypes.h"

typedef struct
{
    cam_ae_handle_t ae_if;
    u32 sensor_gain;
    u32 isp_gain;
    u32 sensor_shutter;
} cus_cam_ae_handle_t;

u32 cus_ae_handle_init(cam_ae_handle_t **, isp_hal_handle_t *, camsensor_handle_t *);
u32 cus_ae_handle_release(cam_ae_handle_t *);
typedef struct
{
    cam_awb_handle_t awb_if;
    u32 Rgain;
    u32 Ggain;
    u32 GRgain;
    u32 Bgain;
    u16 color_tmp;
} cus_cam_awb_handle_t;

typedef struct
{
    cam_af_handle_t af_if;
} cus_cam_af_handle_t;

u32 cus_awb_handle_init(cam_awb_handle_t **, isp_hal_handle_t *, cam_ae_handle_t *, camsensor_handle_t *);
u32 cus_af_handle_init(cam_af_handle_t **, isp_hal_handle_t *, camsensor_handle_t *);
int cus_3a_algo_start();
int cus_3a_algo_stop();

#endif
