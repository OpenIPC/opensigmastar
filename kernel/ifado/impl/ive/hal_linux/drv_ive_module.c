#include "cam_os_wrapper.h"
#include "../hal_common/drv_ive_st.h"
#include "../hal_common/ifado/hal_ive_reg.h"
#include "../hal_common/ifado/hal_ive.h"
#include "../hal_common/hal_ive_common.h"
#include "../hal_common/drv_ive_datatype.h"
#include "../hal_common/drv_ive_module.h"
#include "../../../linux/init/ive/ive_init.h"

int drv_ive_module_get_resource(ive_dev_data *dev_data, ss_phys_addr_t *pu64BankBase)
{
    dev_data->pDevNode = DrvIveOfFindCompatibleNode(NULL, NULL, "sstar,infinity-ive");
    if (!dev_data->pDevNode)
    {
        IVE_MSG(IVE_MSG_ERR, "ive hardware device is unavailable\n");
        return -1;
    }

    if (DrvIveCamOfAddressToResource(dev_data->pDevNode, 0, &pu64BankBase[0]) || DrvIveCamOfAddressToResource(dev_data->pDevNode, 1, &pu64BankBase[1]))
    {
        IVE_MSG(IVE_MSG_ERR, "%s:%d get reg base err.\n", __FUNCTION__, 36);
        return -1;
    }

    dev_data->irq = DrvIveCamOfIrqToResource(dev_data->pDevNode, 0, NULL);
    return 0;
}
