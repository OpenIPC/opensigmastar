#include "cam_os_wrapper.h"
#include "drv_ive_datatype.h"
#include "drv_ive_module.h"
#include "ive_macros.h"
#include "ive_init.h"

int DRV_IVE_MODULE_GetResource(DRV_IVE_DEV_DATA *dev_data, ss_phys_addr_t *pu64BankBase)
{
    int i;

    dev_data->pDevNode = DrvIveOfFindCompatibleNode(NULL, NULL, "sgs,infinity-ive");
    if (!dev_data->pDevNode)
    {
        IVE_MSG(IVE_MSG_ERR, "ive HW dev is unavailable\n");
        return -1;
    }

    for (i = 0; i < 2; i++)
    {
        if (DrvIveCamOfAddressToResource(dev_data->pDevNode, i, &pu64BankBase[i]))
        {
            IVE_MSG(IVE_MSG_ERR, "get reg base err.\n");
            return -1;
        }
    }

    dev_data->irq = DrvIveCamOfIrqToResource(dev_data->pDevNode, 0, NULL);
    return 0;
}
