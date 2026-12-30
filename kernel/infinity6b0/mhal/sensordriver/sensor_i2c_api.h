#ifndef _DRIVER_SENSORDRIVER_DRV_PUB_SENSOR_I2C_API_H_
#define _DRIVER_SENSORDRIVER_DRV_PUB_SENSOR_I2C_API_H_


struct _version_info
{
    short unsigned int major;
    short unsigned int minor;
};

typedef struct _version_info version_info;

struct _I2C_ARRAY
{
    short unsigned int reg;
    short unsigned int data;
};

typedef struct _I2C_ARRAY I2C_ARRAY;

struct _I2C_ARRAY_BURST
{
    short unsigned int reg;
    short unsigned int *data;
};

typedef struct _I2C_ARRAY_BURST I2C_ARRAY_BURST;

typedef enum
{
    I2C_RW_R = 0,
    I2C_RW_W = 1,
} I2C_RW;

struct _I2C_CPX_ARRAY
{
    I2C_RW rw;
    short unsigned int reg;
    short unsigned int data;
};

typedef struct _I2C_CPX_ARRAY I2C_CPX_ARRAY;

typedef enum
{
    I2C_FMT_A8D8 = 0,
    I2C_FMT_A16D8 = 1,
    I2C_FMT_A8D16 = 2,
    I2C_FMT_A16D16 = 3,
    I2C_FMT_END = 4,
} ISP_I2C_FMT;

typedef enum
{
    I2C_LEGACY_MODE = 0,
    I2C_NORMAL_MODE = 1,
} ISP_I2C_MODE;

struct _app_i2c_cfg
{
    ISP_I2C_MODE mode;
    ISP_I2C_FMT fmt;
    unsigned int speed;
    short unsigned int address;
    short unsigned int reserved;
};

typedef struct _app_i2c_cfg app_i2c_cfg;

struct _i2c_handle_t
{
    version_info version;
    void *pdata;
    unsigned int nSensorID;
    int (*i2c_open)(struct _i2c_handle_t *, app_i2c_cfg *);
    int (*i2c_close)(struct _i2c_handle_t *);
    int (*i2c_tx)(struct _i2c_handle_t *, app_i2c_cfg *, short unsigned int, short unsigned int);
    int (*i2c_rx)(struct _i2c_handle_t *, app_i2c_cfg *, short unsigned int, volatile short unsigned int *);
    int (*i2c_array_tx)(struct _i2c_handle_t *, app_i2c_cfg *, I2C_ARRAY *, unsigned int);
    int (*i2c_burst_tx)(struct _i2c_handle_t *, app_i2c_cfg *, I2C_ARRAY_BURST *, unsigned int);
    int (*i2c_burst_rx)(struct _i2c_handle_t *, app_i2c_cfg *, I2C_ARRAY_BURST *, unsigned int);
    int (*i2c_array_rx)(struct _i2c_handle_t *, app_i2c_cfg *, I2C_ARRAY *, unsigned int);
    int (*i2c_array_rw)(struct _i2c_handle_t *, app_i2c_cfg *, I2C_CPX_ARRAY *, unsigned int);
};

typedef struct _i2c_handle_t i2c_handle_t;

#endif
