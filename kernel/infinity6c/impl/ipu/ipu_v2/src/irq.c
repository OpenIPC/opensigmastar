#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/ipu/hal_ipu_datatype.h"
#include "../../../../interface/include/ipu/ipu_datatype_internal.h"
#include "../../../../interface/include/ipu/ipu_common_datatype.h"
#include "../../../../interface/include/ipu/ipu_ccif_datatype.h"
#include "../../../../interface/include/ipu/mi_ipu_internal_datatype.h"
#include "../../../../interface/include/ipu/run_queue.h"
#include "../../../../interface/include/ipu/ipu_task.h"
#include "../../../../interface/include/ipu/hal_ipu_public.h"

#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include "cam_sysfs.h"

int hal_ipudone_to_riscv_isr(uint32_t dev_id);
int hal_swdisp_isr_handle(uint32_t dev_id);

static ipu_dev_t *pgstIpuDev __maybe_unused;
static IPU_Task_Struct_t *pgastTaskStruct[1];
static lfw_ccif_dev_t *pgastLfwCcifDev[1] __maybe_unused;
static MI_U32 gu32IpuVirq;

static irqreturn_t MI_IPU_Isr(int irq, void *dev_id)
{
    IPU_DevInfo_t *pstDevInfo = *(IPU_DevInfo_t **)dev_id;
    MI_U32         u32Devid   = pstDevInfo->stDevInfo.u32DevId;

    if (Hal_Ipu_GetIpuDoneIrqStat(u32Devid))
    {
        hal_ipudone_to_riscv_isr(u32Devid);
    }
    else if (Hal_Ipu_GetSwdispIrqStatus(u32Devid))
    {
        hal_swdisp_isr_handle(u32Devid);
    }
    else
    {
        CamOsPrintf("unknown irq, dev=%u\n", u32Devid);
    }

    return IRQ_HANDLED;
}

static inline int _MI_IPU_Parse_Virq(MI_U32 *pu32Virq)
{
    struct device_node *    np;
    struct platform_device *pdev;

    np = of_find_compatible_node(NULL, NULL, "sstar,dla");
    if (!np)
    {
        CamOsPrintf("fail to find dla device tree node\n");
        return -1;
    }

    pdev = of_find_device_by_node(np);
    if (!pdev)
    {
        CamOsPrintf("fail to find dla device node\n");
        return -1;
    }

    *pu32Virq = CamIrqOfParseAndMap(pdev->dev.of_node, 0);

    return 0;
}

static inline MI_S32 _MI_IPU_RequestIrq(MI_U32 u32DevId, MI_IPU_drv_struct *pstDrvStruct, MI_U32 u32Virq)
{
    MI_S32 s32Ret;

    Hal_Ipu_MaskDlaIrq(u32DevId, (uint32_t)pstDrvStruct->pChipTopSpace);

    s32Ret = request_irq(u32Virq, MI_IPU_Isr, IRQF_TRIGGER_HIGH, "ipu", &pgastTaskStruct[u32DevId]);
    if (s32Ret)
    {
        CamOsPrintf("request_irq failed\n");
    }
    else
    {
        gu32IpuVirq = u32Virq;
    }

    return s32Ret;
}

int MI_IPU_CCIF_dev_init(ipu_dev_t *pstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct)
{
    MI_U32 u32Virq = 0;

    pgastTaskStruct[0] = ppastTaskStruct[0];

    if (_MI_IPU_Parse_Virq(&u32Virq))
    {
        return -1;
    }

    return _MI_IPU_RequestIrq(0, pstDrvStruct, u32Virq);
}

void MI_IPU_CCIF_dev_deinit(void)
{
    if (gu32IpuVirq)
    {
        free_irq(gu32IpuVirq, &pgastTaskStruct[0]);
        gu32IpuVirq = 0;
    }
}
