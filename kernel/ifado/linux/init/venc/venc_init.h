#ifndef _LINUX_INIT_VENC_VENC_INIT_H_
#define _LINUX_INIT_VENC_VENC_INIT_H_


void *DrvVencOfFindCompatibleNode(void *pDevNode, const char *type, const char *compat);

int DrvVencOfDeviceIsAvailable(void *pDevNode);

int DrvVencCamOfIrqToResource(void *pDevNode, int s32DevIdx, void *pRes);

int DrvVencCamOfAddressToResource(void *pDevNode, int s32DevIdx, void **base, int *size);

unsigned int DrvVencCamIrqOfParseAndMap(void *pDevNode, int s32DevIdx);

#endif
