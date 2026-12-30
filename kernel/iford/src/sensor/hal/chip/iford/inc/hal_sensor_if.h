#ifndef _IMPL_SENSOR_HAL_CHIP_IFORD_INC_HAL_SENSOR_IF_H_
#define _IMPL_SENSOR_HAL_CHIP_IFORD_INC_HAL_SENSOR_IF_H_

#include "../../../pub/hal_sensor_if_pub.h"
#include "cam_os_wrapper.h"

typedef enum
{
    E_SNR_HANDLE_PADGPIO = 0,
    E_SNR_HANDLE_PADTOP = 1,
    E_SNR_HANDLE_BLOCK = 2,
    E_SNR_HANDLE_CHIPTOP = 3,
    E_SNR_HANDLE_VIF = 4,
    E_SNR_HANDLE_ID_MAX = 5,
} SnrHandleId_e;

typedef struct
{
    void *nHandle;
    u32 nBasePA;
    u32 nSize;
} SnrHandle_t;

typedef enum
{
    E_SNR_PADMODE_SR0_MIPI = 0,
    E_SNR_PADMODE_SR0_MIPI_RST = 1,
    E_SNR_PADMODE_SR0_MIPI_PDN = 2,
    E_SNR_PADMODE_SR0_MIPI_MCLK = 3,
    E_SNR_PADMODE_SR2_MIPI = 4,
    E_SNR_PADMODE_SR2_MIPI_RST = 5,
    E_SNR_PADMODE_SR2_MIPI_PDN = 6,
    E_SNR_PADMODE_SR2_MIPI_MCLK = 7,
    E_SNR_PADMODE_MAX = 8,
} SnrPadMode_e;

extern SnrPadConfig_t SnrPadModeAttr[E_SNR_PADMODE_MAX];

extern u32 g_au32DaulSnrBindSelect[2];

extern DualSnrPwmConfig_t g_asDualSnrPWMConfig[E_SNR_DUALSNR_RT_PWM_MAX];

extern u32 SnrMclkSupport37125[3];

extern s32 SnrRstGpio[3];

extern s32 SnrPdnGpio[3];

extern u32 SnrRstPol[3];

extern u32 SnrPdnPol[3];

void *HalSnrGetHandle(SnrHandleId_e nHandleId);

int HalSnrShowInfo(void *m);

int HalCsiShowLaneInfo(void *m, u32 nSNRPadID);

#endif
