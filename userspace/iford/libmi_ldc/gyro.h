#ifndef _GYRO_H_
#define _GYRO_H_

enum gyro_fifo_type
{
    GYROSENSOR_ZA_FIFO_EN = 1,
    GYROSENSOR_YA_FIFO_EN = 2,
    GYROSENSOR_XA_FIFO_EN = 4,
    GYROSENSOR_ZG_FIFO_EN = 16,
    GYROSENSOR_YG_FIFO_EN = 32,
    GYROSENSOR_XG_FIFO_EN = 64,
    GYROSENSOR_TEMP_FIFO_EN = 128,
    GYROSENSOR_FIFO_MAX_EN = 255,
};

struct gyro_arg_sample_rate
{
    unsigned int rate;
};

typedef struct gyro_arg_sample_rate gyro_arg_sample_rate_t;

struct gyro_arg_sensitivity
{
    short unsigned int num;
    short unsigned int den;
};

struct gyro_arg_dev_mode
{
    char fifo_mode;
    unsigned char fifo_type;
};

struct gyro_arg_fifo_info
{
    unsigned char gx_start;
    unsigned char gx_end;
    unsigned char gy_start;
    unsigned char gy_end;
    unsigned char gz_start;
    unsigned char gz_end;
    unsigned char ax_start;
    unsigned char ax_end;
    unsigned char ay_start;
    unsigned char ay_end;
    unsigned char az_start;
    unsigned char az_end;
    unsigned char temp_start;
    unsigned char temp_end;
    unsigned char bytes_pre_data;
    unsigned char is_big_endian;
    short unsigned int max_fifo_cnt;
};

#endif
