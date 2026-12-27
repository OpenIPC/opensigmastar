#ifndef _HAL_SENSOR_IF_PUB_H_
#define _HAL_SENSOR_IF_PUB_H_


#include "cam_os_wrapper.h"
#include "drv_ss_cus_sensor.h"

typedef struct
{
    u32 uLoSt;
    u32 uLoEnd;
    u32 uPeriod;
    u32 uParam;
} SsmTimingParam_t;

enum
{
    E_VIF_SNR0_PAD_PAR_MODE = 0,
    E_VIF_SNR0_PAD_PAR_RST_MODE,
    E_VIF_SNR0_PAD_PAR_PDN_MODE,
    E_VIF_SNR0_PAD_PAR_MCLK_MODE,
    E_VIF_SNR0_PAD_USE_BUS_TYPE,
    E_VIF_SNR0_PAD_MIPI_MODE,
    E_VIF_SNR0_PAD_MIPI_RST_MODE,
    E_VIF_SNR0_PAD_MIPI_PDN_MODE,
    E_VIF_SNR0_PAD_MIPI_MCLK_MODE,
    E_VIF_SNR0_PAD_MIPI_MCLK_ID,
    E_VIF_SNR2_PAD_USE_BUS_TYPE,
    E_VIF_SNR2_PAD_MIPI_MODE,
    E_VIF_SNR2_PAD_MIPI_RST_MODE,
    E_VIF_SNR2_PAD_MIPI_PDN_MODE,
    E_VIF_SNR2_PAD_MIPI_MCLK_MODE,
    E_VIF_SNR2_PAD_MIPI_MCLK_ID,
    E_SNR_PAD_MODE_MAX,
};

typedef struct
{
    u32 nPadConfigMode;
    char nPadConfigName[32];
} SnrPadConfig_t;

typedef enum
{
    E_SENSOR_PIXEL_SHIFT_OFF = 0,
    E_SENSOR_PIXEL_SHIFT_2BIT = 1,
    E_SENSOR_PIXEL_SHIFT_4BIT = 2,
    E_SENSOR_PIXEL_SHIFT_6BIT = 3,
} SensorPixelBitShift_e;

s32 HAL_SENSOR_SetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane);

s32 HAL_SENSOR_GetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nNumLane);

s32 HAL_SENSOR_SetRstGpio(u32 nSNRPadID, u32 u32Gpio);

s32 HAL_SENSOR_SetPdnGpio(u32 nSNRPadID, u32 u32Gpio);

s32 HAL_SENSOR_RegBankAddrMap(void);

void HAL_SENSOR_RegBankAddrUnmap(void);

void HAL_SENSOR_SetParaPinMSBShift(u32 nSNRPadID, u32 ShiftBit);

u32 HAL_SENSOR_GetParaPinMSBShift(u32 nSNRPadID);

s32 HAL_SENSOR_ConvertMclk(CUS_MCLK_FREQ eMclk, u32 *Mclk);

s32 HAL_SENSOR_GetMclkId(u32 nSNRPadID, u32 eBusType, u32 *u32MclkId);

u32 HAL_SENSOR_GetMclkMax(u32 u32MclkHandleID);

s32 HAL_SENSOR_SetPadMode(u8 nModeId, u32 mode);

s32 HAL_SENSOR_SetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara);

s32 HAL_SENSOR_SetRst(u32 nSNRPadID, u32 eBusType, u32 OnOff);

s32 HAL_SENSOR_SetPdwn(u32 nSNRPadID, u32 eBusType, u32 OnOff);

s32 HAL_SENSOR_GetDevIdBySnrPadId(u32 nSNRPadID, u32 *DevID);

s32 HAL_SENSOR_GetGroupIdBySnrPadId(u32 nSNRPadID, u32 *pGroupId);

s32 HAL_SENSOR_SetGroupIdBySnrPadId(u32 nSNRPadID, u32 groupId);

s32 HAL_SENSOR_VcmSetI2CMaster(u32 nGroup, u32 nI2CMaster);

s32 HAL_SENSOR_VcmGetI2CMaster(u32 nGroup);

s32 HAL_SENSOR_GetRstGpio(u32 nSNRPadID);

s32 HAL_SENSOR_GetPdnGpio(u32 nSNRPadID);

u8 HAL_SENSOR_GetRstPolMode(u32 nSNRPadID);

u8 HAL_SENSOR_GetPdnPolMode(u32 nSNRPadID);

void HAL_SENSOR_SetAllPadIn(u32 nGroup, u32 nMode);

s32 HAL_SENSOR_DataIeConfig(u32 group, u32 nValue);

s32 HAL_SENSOR_GetChnBySnrPadId(u32 nSNRPadID, u32 *nVifDev);

s32 HAL_SENSOR_GetSnrPadIdByGroupId(u32 group, u32 *nSNRPadID);

#endif
