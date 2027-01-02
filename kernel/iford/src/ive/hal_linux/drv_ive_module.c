#include "cam_os_wrapper.h"
#include "../hal_common/drv_ive_st.h"
#include "../hal_common/iford/hal_ive_reg.h"
#include "../hal_common/iford/hal_ive.h"
#include "../hal_common/hal_ive_common.h"
#include "../hal_common/drv_ive_datatype.h"
#include "../hal_common/drv_ive_module.h"
#include "ive_init.h"

int drv_ive_module_get_resource(ive_dev_data *dev_data, ss_phys_addr_t *pu64BankBase)
{
    void *pvVar1;
    char *p0;
    int iVar2;
    u32 uVar3;
    int iVar4;

    pvVar1 = DrvIveOfFindCompatibleNode(NULL,NULL,"sstar,infinity-ive");
    dev_data->pDevNode = pvVar1;
    if (pvVar1 == NULL)
    {
        p0 = "[%s, %s] ive HW dev is unavailable\n";
    LAB_6000399a:
        CamOsPrintf(p0,"(3)","drv_ive_module_get_resource");
        iVar4 = -1;
    }
    else
    {
        iVar4 = 0;
        do
        {
            iVar2 = DrvIveCamOfAddressToResource(dev_data->pDevNode,iVar4,pu64BankBase + iVar4);
            if (iVar2 != 0)
            {
                p0 = "[%s, %s] get reg base err.\n";
                goto LAB_6000399a;
            }
            iVar4 = iVar4 + 1;
        } while (iVar4 != 3);
        uVar3 = DrvIveCamOfIrqToResource(dev_data->pDevNode,0,NULL);
        dev_data->irq = uVar3;
        iVar4 = 0;
    }
    return iVar4;
}
