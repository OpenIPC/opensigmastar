#ifndef _DRIVER_SENSORDRIVER_DRV_PUB_SENSOR_SPI_API_H_
#define _DRIVER_SENSORDRIVER_DRV_PUB_SENSOR_SPI_API_H_

#include "cam_os_wrapper.h"
#include "sensor_i2c_api.h"

typedef enum
{
    SPI_FMT_A8D8 = 0,
    SPI_FMT_A16D8 = 1,
    SPI_FMT_A8D16 = 2,
    SPI_FMT_A16D16 = 3,
    SPI_FMT_END = 4,
} ISP_SPI_FMT;

struct _app_spi_cfg
{
    ISP_SPI_FMT fmt;
    u8 u8bis_per_word;
    u8 u8Mode;
    u32 Speed;
    u16 RESERVED;
} __attribute__((packed));

typedef struct _app_spi_cfg app_spi_cfg;

struct _spi_handle_t
{
    version_info version __attribute__((aligned(1)));
    void *pdata;
    u32 nSensorID;
    int (*spi_open)(struct _spi_handle_t *, app_spi_cfg *);
    int (*spi_close)(struct _spi_handle_t *);
    int (*spi_tx)(struct _spi_handle_t *, app_spi_cfg *, u16, u16);
    int (*spi_rx)(struct _spi_handle_t *, app_spi_cfg *, u16, volatile u16 *);
} __attribute__((aligned(4)));

typedef struct _spi_handle_t spi_handle_t;

#endif
