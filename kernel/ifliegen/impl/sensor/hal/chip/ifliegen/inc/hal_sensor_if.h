#ifndef _HAL_SENSOR_IF_H_
#define _HAL_SENSOR_IF_H_


#include "cam_os_wrapper.h"
#include "hal_sensor_if_pub.h"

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

extern SnrPadConfig_t g_snrPadModeAttr[16];

extern u32 SnrMclkSupport37125[3];

extern s32 SnrRstGpio[3];

extern s32 SnrPdnGpio[3];

extern u32 SnrRstPol[3];

extern u32 SnrPdnPol[3];

void *HalSnrGetHandle(SnrHandleId_e nHandleId);

int HalSnrShowInfo(void *m);

int HAL_CSI_ShowLaneInfo(void *m, u32 nSNRPadID);

#endif
