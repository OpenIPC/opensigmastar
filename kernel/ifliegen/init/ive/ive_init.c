#include "ive_init.h"
#include "mi_module.h"
#include "mi_of.h"

void *DrvIveOfFindCompatibleNode(void *pDevNode, const char *pu8Type, const char *pu8Compat)
{
    return of_find_compatible_node(pDevNode, pu8Type, pu8Compat);
}

int DrvIveCamOfAddressToResource(void *pDevNode, int s32ResourceIdx, unsigned long long *pBankBase)
{
    struct resource res;
    int             ret = mi_of_address(pDevNode, s32ResourceIdx, &res);

    if (!ret && pBankBase)
        *pBankBase = res.start;
    return ret;
}

int DrvIveCamOfIrqToResource(void *pDevNode, int s32ResourceIdx, void *pRes)
{
    return CamOfIrqToResource(pDevNode, s32ResourceIdx, pRes);
}

MI_MODULE(ive);
