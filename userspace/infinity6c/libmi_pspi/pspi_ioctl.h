#ifndef _PSPI_IOCTL_H_
#define _PSPI_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_pspi_datatype.h"

typedef struct
{
    MI_PSPI_DEV stPspiDev;
    MI_PSPI_Msg_t pspi_msg;
} MI_PSPI_TRANSFER_t;

typedef struct
{
    MI_PSPI_DEV stPspiDev;
    MI_PSPI_Param_t stSpiParam;
} MI_PSPI_CREATE_DEVICE_t;

typedef struct
{
    MI_PSPI_DEV stPspiDev;
} MI_PSPI_DESTROY_DEVICE_t;

typedef struct
{
    MI_PSPI_DEV stPspiDev;
    MI_PSPI_Param_t stSpiParam;
} MI_PSPI_CONFIG_PARAM_t;

typedef struct
{
    MI_PSPI_DEV stPspiDev;
} MI_PSPI_ENABLE_DISABLE;

#endif
