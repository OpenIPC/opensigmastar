#ifndef _MHAL_CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_OS_API_H_
#define _MHAL_CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_OS_API_H_


int HalAudApiDtsInit(void);

int HalAudApiAoAmpEnable(unsigned int bEnable, signed char s8Ch);

int HalAudApiGetIrqId(unsigned int *pIrqId);

#endif
