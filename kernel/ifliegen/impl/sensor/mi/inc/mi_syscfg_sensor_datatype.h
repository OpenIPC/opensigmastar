#ifndef _MI_SYSCFG_SENSOR_DATATYPE_H_
#define _MI_SYSCFG_SENSOR_DATATYPE_H_

typedef struct MI_SYSCFG_SENSOR_ExternalConfigClock_s MI_SYSCFG_SENSOR_ExternalConfigClock_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfigCommon_s MI_SYSCFG_SENSOR_ExternalConfigCommon_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfigData_s MI_SYSCFG_SENSOR_ExternalConfigData_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfigI2c_s MI_SYSCFG_SENSOR_ExternalConfigI2c_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfigLvds_s MI_SYSCFG_SENSOR_ExternalConfigLvds_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfigMipi_s MI_SYSCFG_SENSOR_ExternalConfigMipi_t;
typedef struct MI_SYSCFG_SENSOR_ExternalConfig_s MI_SYSCFG_SENSOR_ExternalConfig_t;
typedef struct MI_SYSCFG_SENSOR_ExternalGpioConfig_s MI_SYSCFG_SENSOR_ExternalGpioConfig_t;
typedef struct MI_SYSCFG_SENSOR_ExternalPadMuxConfig_s MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t;

#include "mi_common_datatype.h"

typedef enum
{
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX = 0,
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO = 1,
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI = 2,
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C = 3,
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK = 4,
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_LVDS = 5,
    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MAX = 6,
} MI_SYSCFG_SENSOR_ExternalConfigHwClass_e;

struct MI_SYSCFG_SENSOR_ExternalConfigCommon_s
{
    char cName[32];
    MI_S32 s32Value;
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfigCommon_s MI_SYSCFG_SENSOR_ExternalConfigCommon_t;

struct MI_SYSCFG_SENSOR_ExternalPadMuxConfig_s
{
    MI_SYSCFG_SENSOR_ExternalConfigCommon_t stPadMuxConfig[24];
    MI_U32 u32ConfigGroupNum;
};

typedef struct MI_SYSCFG_SENSOR_ExternalPadMuxConfig_s MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t;

struct MI_SYSCFG_SENSOR_ExternalGpioConfig_s
{
    MI_S16 s16RstGpio;
    MI_S16 s16PdnGpio;
};

typedef struct MI_SYSCFG_SENSOR_ExternalGpioConfig_s MI_SYSCFG_SENSOR_ExternalGpioConfig_t;

struct MI_SYSCFG_SENSOR_ExternalConfigMipi_s
{
    MI_U8 u8LaneSelect[16];
    MI_U8 u8LaneSwap[16];
    MI_U8 u8LaneNum;
    MI_U8 u8HdrLaneNum;
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfigMipi_s MI_SYSCFG_SENSOR_ExternalConfigMipi_t;

struct MI_SYSCFG_SENSOR_ExternalConfigI2c_s
{
    MI_U32 u32BitRate;
    MI_U8 u8SlaveId;
    MI_U8 u8BusMaster;
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfigI2c_s MI_SYSCFG_SENSOR_ExternalConfigI2c_t;

struct MI_SYSCFG_SENSOR_ExternalConfigClock_s
{
    MI_U32 u32Mclk;
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfigClock_s MI_SYSCFG_SENSOR_ExternalConfigClock_t;

struct MI_SYSCFG_SENSOR_ExternalConfigLvds_s
{
    MI_U8 u8LaneSelect[16];
    MI_U8 u8LaneSwap[16];
    MI_U8 u8LaneNum;
    MI_U8 u8HdrLaneNum;
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfigLvds_s MI_SYSCFG_SENSOR_ExternalConfigLvds_t;

typedef union
{
    MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t tExtCfgPadmux;
    MI_SYSCFG_SENSOR_ExternalGpioConfig_t tExtCfgGpio;
    MI_SYSCFG_SENSOR_ExternalConfigMipi_t tExtCfgMipi;
    MI_SYSCFG_SENSOR_ExternalConfigI2c_t tExtCfgI2c;
    MI_SYSCFG_SENSOR_ExternalConfigClock_t tExtCfgClock;
    MI_SYSCFG_SENSOR_ExternalConfigLvds_t tExtCfgLvds;
} MI_SYSCFG_SENSOR_EXTERNAL_CONFIG_U;

struct MI_SYSCFG_SENSOR_ExternalConfig_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32SensorPadId;
    MI_SYSCFG_SENSOR_ExternalConfigHwClass_e eHwClass;
    MI_SYSCFG_SENSOR_EXTERNAL_CONFIG_U uExternalConfig;
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfig_s MI_SYSCFG_SENSOR_ExternalConfig_t;

struct MI_SYSCFG_SENSOR_ExternalConfigData_s
{
    MI_U32 u32SnrCnt;
    MI_SYSCFG_SENSOR_ExternalConfig_t stSnrExtCfg[48];
};

typedef struct MI_SYSCFG_SENSOR_ExternalConfigData_s MI_SYSCFG_SENSOR_ExternalConfigData_t;

#endif
