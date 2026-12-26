#ifndef _HAL_VIF_PUB_H_
#define _HAL_VIF_PUB_H_

typedef struct HAL_VIF_CmdqIf_s VifCmdqIf_t;

#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"

s32 HAL_VIF_Init(void);

void HAL_VIF_DeInit(void);

int HAL_VIF_ShowInfo(u32 chnId, void *m);

int HAL_VIF_GetInfo(u32 chnId, VifHalInfo_t *pInfo);

void HAL_VIF_GpioSelectWM(VifCmdqIf_t *handle, u32 offset, u32 mask, u32 value);

void HAL_VIF_GpioRead(u32 offset, u32 mask, u32 *value);

#endif
