#ifndef _LINUX_INIT_IVE_IVE_INIT_H_
#define _LINUX_INIT_IVE_IVE_INIT_H_


void *DrvIveOfFindCompatibleNode(void *pDevNode, const char *pu8Type, const char *pu8Compat);

int DrvIveCamOfAddressToResource(void *pDevNode, int s32ResourceIdx, long long unsigned int *pBankBase);

int DrvIveCamOfIrqToResource(void *pDevNode, int s32ResourceIdx, void *pRes);

#endif
