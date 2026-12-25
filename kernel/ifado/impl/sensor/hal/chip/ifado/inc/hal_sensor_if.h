#ifndef _IMPL_SENSOR_HAL_CHIP_IFADO_INC_HAL_SENSOR_IF_H_
#define _IMPL_SENSOR_HAL_CHIP_IFADO_INC_HAL_SENSOR_IF_H_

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

extern SnrPadConfig_t SnrPadModeAttr[8];

extern u32 g_au32DaulSnrBindSelect[2];

extern DualSnrPwmConfig_t g_asDualSnrPWMConfig[3];

extern u32 SnrMclkSupport37125[3];

extern s32 SnrRstGpio[3];

extern s32 SnrPdnGpio[3];

extern u32 SnrRstPol[3];

extern u32 SnrPdnPol[3];

int HalSnrShowInfo(void *m);

int HalCsiShowLaneInfo(void *m, u32 nSNRPadID);

#endif
