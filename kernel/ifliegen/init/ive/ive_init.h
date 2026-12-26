#ifndef _IVE_INIT_H_
#define _IVE_INIT_H_

void *DrvIveOfFindCompatibleNode(void *pDevNode, const char *pu8Type, const char *pu8Compat);
int   DrvIveCamOfAddressToResource(void *pDevNode, int s32ResourceIdx, unsigned long long *pBankBase);
int   DrvIveCamOfIrqToResource(void *pDevNode, int s32ResourceIdx, void *pRes);

#endif
