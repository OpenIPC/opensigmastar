#ifndef _IMPL_SENSOR_HAL_PUB_HAL_SENSOR_IF_PUB_H_
#define _IMPL_SENSOR_HAL_PUB_HAL_SENSOR_IF_PUB_H_

#include "../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u32 nPadConfigMode;
    char nPadConfigName[32];
} SnrPadConfig_t;

typedef struct
{
    u8 nDualSnrPwmConfig;
    char nDualSnrPwmName[32];
} DualSnrPwmConfig_t;

typedef enum
{
    E_SENSOR_PIXEL_SHIFT_OFF = 0,
    E_SENSOR_PIXEL_SHIFT_2BIT = 1,
    E_SENSOR_PIXEL_SHIFT_4BIT = 2,
    E_SENSOR_PIXEL_SHIFT_6BIT = 3,
} SensorPixelBitShift_e;

typedef enum
{
    E_SNR_DUALSNR_RT_PWM_SYNC = 0,
    E_SNR_DUALSNR_RT_PWM_PIN = 1,
    E_SNR_DUALSNR_RT_PWM_CYCLE = 2,
    E_SNR_DUALSNR_RT_PWM_MAX = 3,
} SnrDualSnrPwmConfig_e;

typedef enum
{
    E_SNR_PCLK_MIPI_0 = 0,
    E_SNR_PCLK_MIPI_1 = 1,
    E_SNR_PCLK_MIPI_2 = 2,
    E_SNR_PCLK_MIPI_3 = 3,
    E_SNR_PLCK_BT656_P0_0 = 4,
    E_SNR_PLCK_BT656_P0_1 = 5,
    E_SNR_PLCK_BT656_P1_0 = 6,
    E_SNR_PLCK_BT656_P1_1 = 7,
    E_SNR_PLCK_SENSOR = 8,
} SnrPclk_e;

s32 HalSensorSetI2CMaster(u32 nPad, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane);

s32 HalSensorGetI2CMaster(u32 nPad, CUS_SENIF_BUS eBusIf, u32 nNumLane);

s32 HalSnrRegBankAddrMap(void);

void HalSnrRegBankAddrUnmap(void);

void HalSnrSetParaPinMSBShift(u32 nSNRPadID, u32 ShiftBit);

u32 HalSnrGetParaPinMSBShift(u32 nSNRPadID);

s32 HalSnrConvertMclk(CUS_MCLK_FREQ eMclk, u32 *Mclk);

s32 HalSensorGetMclkId(u32 nSNRPadID, u32 eBusType, u32 *u32MclkId);

u32 HalSnrGetMclkMax(u32 u32MclkHandleID);

s32 HalSnrSetPadMode(u8 nModeId, u32 mode);

s32 HalSnrSetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara);

s32 HalSnrSetRst(u32 nSNRPadID, u32 eBusType, u32 OnOff);

s32 HalSnrSetPdwn(u32 nSNRPadID, u32 eBusType, u32 OnOff);

s32 HalSnrSetRstGpio(u32 nSNRPadID, s32 nGpio);

s32 HalSnrSetPdnGpio(u32 nSNRPadID, s32 nGpio);

s32 HalSnrSetRstPolMode(u32 nSNRPadID, u32 nPol);

s32 HalSnrSetPdnPolMode(u32 nSNRPadID, u32 nPol);

s32 HalSnrGetGroupIdBySnrPadId(u32 nSNRPadID, u32 *group);

s32 HalSnrSetGroupIdBySnrPadId(u32 nSNRPadID, u32 group);

void HalSnrSetVifPclkSource(u32 nSNRPadID, SnrPclk_e eClk, u8 inverse, u8 gating);

#endif
