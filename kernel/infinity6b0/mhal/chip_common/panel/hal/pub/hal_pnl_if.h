#ifndef _MHAL_CHIP_COMMON_PANEL_HAL_PUB_HAL_PNL_IF_H_
#define _MHAL_CHIP_COMMON_PANEL_HAL_PUB_HAL_PNL_IF_H_


unsigned char HalPnlIfInit(void);

unsigned char HalPnlIfDeInit(void);

unsigned char HalPnlIfQuery(void *pCtx, void *pCfg);

#endif
