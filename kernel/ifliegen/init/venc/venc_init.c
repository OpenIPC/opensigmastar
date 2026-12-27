#include "mi_module.h"
#include "mi_of.h"
#include "mi_venc_datatype.h"
#include "venc_init.h"

extern MI_VENC_UserRcCallback_t g_stVencUserCb;

void *DrvVencOfFindCompatibleNode(void *pDevNode, const char *type, const char *compat)
{
    return of_find_compatible_node(pDevNode, type, compat);
}

int DrvVencOfDeviceIsAvailable(void *pDevNode)
{
    return of_device_is_available(pDevNode);
}

int DrvVencCamOfIrqToResource(void *pDevNode, int s32DevIdx, void *pRes)
{
    return CamOfIrqToResource(pDevNode, s32DevIdx, pRes);
}

int DrvVencCamOfAddressToResource(void *pDevNode, int s32DevIdx, void **base, int *size)
{
    struct resource res;
    int             ret = mi_of_address(pDevNode, s32DevIdx, &res);

    if (ret)
        return ret;
    if (base)
        *base = (void *)(unsigned long)res.start;
    if (size)
        *size = resource_size(&res);
    return 0;
}

unsigned int DrvVencCamIrqOfParseAndMap(void *pDevNode, int s32DevIdx)
{
    return CamIrqOfParseAndMap(pDevNode, s32DevIdx);
}

EXPORT_SYMBOL(g_stVencUserCb);

MI_MODULE(venc);
