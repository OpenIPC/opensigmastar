#include <linux/io.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../impl/isp/hal_common/mload_common.h"

extern void *gp_pIoBase;

void MloadWarperInit(void)
{
    if (!gp_pIoBase)
    {
        gp_pIoBase = ioremap(0x1F000000, 0x400000);
    }
}

void MloadWarperDeInit(void)
{
    if (gp_pIoBase)
    {
        iounmap(gp_pIoBase);
        gp_pIoBase = NULL;
    }
}
