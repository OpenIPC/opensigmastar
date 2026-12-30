#ifndef _CHIP_COMMON_VPE_HAL_COMMON_INC_HAL_SCL_IF_H_
#define _CHIP_COMMON_VPE_HAL_COMMON_INC_HAL_SCL_IF_H_

#include "../../infinity6e/scl/inc/hal_scl_st.h"

unsigned char HalSclQuery(void *pCtx, void *pCfg);

unsigned char HalSclCloseHw(void *pCtx);

unsigned char HalSclCreateChannel(void *pCtx);

unsigned char HalSclWaitDone(void *pCtx, HalSclWaitDoneType_e enWait);

void HalSclInit(void);

void HalSclDeInit(void);

#endif
