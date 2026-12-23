#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_SYS_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_SYS_H_


void DrvJpeSysInit(void *pDev, const char *u8Type);

void DrvJpeSysDeinit(void *pDev, const char *u8Type);

void DrvVcodecSysInit(void *pDev, const char *pu8Type);

void DrvVcodecSysDeinit(void *pDev, const char *pu8Type);

#endif
