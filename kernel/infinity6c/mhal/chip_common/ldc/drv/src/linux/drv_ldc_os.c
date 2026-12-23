#include <linux/fs.h>
#include <linux/err.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include "cam_sysfs.h"
#include "../../../hal/common/pub/hal_ldc_def_all.h"
#include "cam_os_wrapper.h"

#define LDC_RIU_IO_OFFSET 0xDE000000

UINT32 DrvLdcDeviceGetResourceBank(UINT32 u32DevId, void **ppvLdcBase, UINT32 *pu32Size)
{
    struct device_node *devNode;
    struct resource     res;
    char                compatible[16];

    if (!ppvLdcBase || !pu32Size)
        return LDC_ERR_GET_BANK_ADDR_FAIL;

    if (u32DevId)
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc%d", u32DevId);
    else
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc");

    devNode = of_find_compatible_node(NULL, NULL, compatible);
    if (!devNode || CamOfAddressToResource(devNode, 0, &res))
        return LDC_ERR_GET_BANK_ADDR_FAIL;

    *ppvLdcBase = (void *)(UINT32)(res.start + LDC_RIU_IO_OFFSET);
    *pu32Size   = res.end - res.start;

    return LDC_ERR_NONE;
}

UINT32 DrvLdcDeviceGetResourceIrq(UINT32 u32DevId, UINT32 *pu32IrqNum)
{
    struct device_node *devNode;
    char                compatible[16];

    if (!pu32IrqNum)
        return LDC_ERR_GET_IRQ_NUM_FAIL;

    if (u32DevId)
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc%d", u32DevId);
    else
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc");

    devNode = of_find_compatible_node(NULL, NULL, compatible);
    if (!devNode)
        return LDC_ERR_GET_IRQ_NUM_FAIL;

    *pu32IrqNum = CamIrqOfParseAndMap(devNode, 0);

    return LDC_ERR_NONE;
}

long unsigned int DrvLdcGetFileSize(void *pfp)
{
    struct file *fp = (struct file *)pfp;
    off_t        retval;
    loff_t       resCur, resEnd;

    if (IS_ERR(fp))
        return 0;

    resCur = vfs_llseek(fp, 0, SEEK_CUR);
    retval = resCur;
    if (retval != resCur)
        return 0;

    resEnd = vfs_llseek(fp, 0, SEEK_END);

    vfs_llseek(fp, resCur, SEEK_SET);

    retval = resEnd;
    if (retval != resEnd)
        return 0;

    return retval - (off_t)resCur;
}
