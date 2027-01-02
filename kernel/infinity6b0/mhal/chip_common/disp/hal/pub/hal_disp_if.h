#ifndef _MHAL_CHIP_COMMON_DISP_HAL_PUB_HAL_DISP_IF_H_
#define _MHAL_CHIP_COMMON_DISP_HAL_PUB_HAL_DISP_IF_H_


unsigned char HalDispIfInit(void);

unsigned char HalDispIfDeInit(void);

unsigned char HalDispIfQuery(void *pCtx, void *pCfg);

#endif
