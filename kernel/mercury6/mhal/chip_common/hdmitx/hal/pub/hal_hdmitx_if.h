#ifndef _CHIP_COMMON_HDMITX_HAL_PUB_HAL_HDMITX_IF_H_
#define _CHIP_COMMON_HDMITX_HAL_PUB_HAL_HDMITX_IF_H_

#include <linux/types.h>

bool HalHdmitxIfInit(void);

bool HalHdmitxIfQuery(void *pCtx, void *pCfg);

#endif
