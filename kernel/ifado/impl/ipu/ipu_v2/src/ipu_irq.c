#include "cam_os_wrapper.h"
#include "../../../../interface/include/ipu/hal_ipu_public.h"
#include "../../../../interface/include/ipu/ipu_irq.h"
#include "../../../../interface/include/ipu/ipu_task.h"

#define IPU_CORE_NUM 1

int hal_ipudone_to_riscv_isr(uint32_t dev_id);

static IPU_Task_Struct_t *pgastTaskStruct;
static MI_BOOL            _bIrqRequested;

static int _MI_IPU_Parse_Virq(MI_U32 *pu32Virq)
{
    return MI_IPU_ParseIrq(pu32Virq, IPU_CORE_NUM);
}

static irqreturn_t MI_IPU_Isr(int irq, void *dev_id)
{
    IPU_Task_Struct_t *pastTaskStruct = *(IPU_Task_Struct_t **)dev_id;
    uint32_t           u32DevId       = pastTaskStruct->stDevInfo.u32DevId;

    if (Hal_Ipu_GetIpuDoneIrqStat(u32DevId))
        hal_ipudone_to_riscv_isr(u32DevId);
    else if (Hal_Ipu_GetEndTaskIrqStat(u32DevId))
        MI_IPU_CancelTaskDone(u32DevId);
    else
        CamOsPrintf("unknown irq, dev=%u\n", u32DevId);

    return IRQ_HANDLED;
}

static int _MI_IPU_RequestIrq(MI_IPU_drv_struct *pstDrvStruct, MI_U32 u32Virq)
{
    int ret;

    Hal_Ipu_MaskDlaIrq(0, (unsigned long)pstDrvStruct->pChipTopSpace);
    ret = CamOsIrqRequest(u32Virq, (void *)MI_IPU_Isr, "ipu", &pgastTaskStruct);
    if (ret)
        CamOsPrintf("request_irq failed\n");

    return ret;
}

int MI_IPU_CCIF_dev_init(ipu_dev_t *pstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct)
{
    int ret;

    pgastTaskStruct = ppastTaskStruct[0];

    ret = _MI_IPU_Parse_Virq(pstIpuDev->au32Virq);
    if (!ret)
        ret = _MI_IPU_RequestIrq(pstDrvStruct, pstIpuDev->au32Virq[0]);
    _bIrqRequested = !ret;

    return ret;
}

int MI_IPU_CCIF_dev_deinit(ipu_dev_t *pstIpuDev)
{
    if (_bIrqRequested)
        CamOsIrqFree(pstIpuDev->au32Virq[0], &pgastTaskStruct);
    _bIrqRequested = 0;
    return 0;
}
