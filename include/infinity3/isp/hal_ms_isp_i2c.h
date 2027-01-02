#ifndef _HAL_MS_ISP_I2C_H_
#define _HAL_MS_ISP_I2C_H_

#include <pthread.h>
#include "isp_i2c_api.h"
#include "hal_kernel_isp.h"
#include "MsTypes.h"

struct _i2c_handle_t;

typedef struct
{
    int timeout;
    int u4ISPClk;
    pthread_mutex_t i2c_mutex;
    volatile isp7_i2c_cfg_t *i2c_cfg;
    int (*i2c_setmode)(struct _i2c_handle_t *, ISP_I2C_MODE);
    int (*i2c_setfmt)(struct _i2c_handle_t *, ISP_I2C_FMT);
    int (*i2c_setspeed)(struct _i2c_handle_t *, int, int);
    int (*i2c_get_status)(struct _i2c_handle_t *, short *);
    int (*i2c_reset)(struct _i2c_handle_t *);
    int (*i2c_enable)(struct _i2c_handle_t *, bool);
    int (*i2c_settimeout)(struct _i2c_handle_t *, int);
} i2c_private_data;

int isp_i2c_init(i2c_handle_t **, volatile void *);
int isp_i2c_release(i2c_handle_t *);
int isp_i2c_setISPClk(i2c_handle_t *, u32);
int WriteI2C(i2c_handle_t *, u32, u32, u32, u32, u32, u32);
int ReadI2C(i2c_handle_t *, u32, u32, u32, u32, u32, u32 *);

#endif
