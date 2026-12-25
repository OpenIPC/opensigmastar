#include <linux/of.h>
#include <linux/of_address.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "../common/mi_common_internal.h"
#include "ive_init.h"

int  ive__module_init(void) __attribute__((weak));
void ive__module_exit(void) __attribute__((weak));

void *DrvIveOfFindCompatibleNode(void *pDevNode, const char *pu8Type, const char *pu8Compat)
{
    return of_find_compatible_node(pDevNode, pu8Type, pu8Compat);
}

int DrvIveCamOfAddressToResource(void *pDevNode, int s32ResourceIdx, long long unsigned int *pBankBase)
{
    struct resource stRes;

    memset(&stRes, 0, sizeof(stRes));
    if (CamOfAddressToResource(pDevNode, s32ResourceIdx, &stRes))
    {
        printk("%s:%d get reg base err.\n", __FUNCTION__, 38);
        return -EINVAL;
    }

    if (pBankBase)
    {
        *pBankBase = stRes.start;
    }
    return 0;
}

int DrvIveCamOfIrqToResource(void *pDevNode, int s32ResourceIdx, void *pRes)
{
    return CamOfIrqToResource(pDevNode, s32ResourceIdx, pRes);
}

MI_MODULE_DEFINE(ive, ive__module_init, ive__module_exit);
