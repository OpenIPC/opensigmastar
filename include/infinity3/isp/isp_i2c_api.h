#ifndef _ISP_I2C_API_H_
#define _ISP_I2C_API_H_

#include "MsTypes.h"

struct _i2c_handle_t;

struct _I2C_ARRAY
{
    unsigned short reg;
    unsigned short data;
};

typedef struct _I2C_ARRAY I2C_ARRAY;
typedef enum
{
    I2C_RW_R = 0,
    I2C_RW_W = 1,
} I2C_RW;

struct _I2C_CPX_ARRAY
{
    I2C_RW rw;
    unsigned short reg;
    unsigned short data;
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
    u32 speed;
    u16 address;
    u16 reserved;
};

typedef struct _app_i2c_cfg app_i2c_cfg;
struct _i2c_handle_t
{
    int version;
    void *pdata;
    int (*i2c_open)(struct _i2c_handle_t *, app_i2c_cfg *);
    int (*i2c_close)(struct _i2c_handle_t *);
    int (*i2c_tx)(struct _i2c_handle_t *, app_i2c_cfg, short, short);
    int (*i2c_rx)(struct _i2c_handle_t *, app_i2c_cfg, short, volatile short *);
    int (*i2c_array_tx)(struct _i2c_handle_t *, app_i2c_cfg, I2C_ARRAY *, int);
    int (*i2c_array_rx)(struct _i2c_handle_t *, app_i2c_cfg, I2C_ARRAY *, int);
    int (*i2c_array_rw)(struct _i2c_handle_t *, app_i2c_cfg, I2C_CPX_ARRAY *, int);
};

typedef struct _i2c_handle_t i2c_handle_t;

#endif
