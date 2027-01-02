#include "cam_os_wrapper.h"
#include "../../include/hal_ipu_public.h"
#include "../../include/ipu_irq.h"
#include "../../include/ipu_task.h"

#define IPU_CORE_NUM 1

int hal_ipudone_to_riscv_isr(uint32_t dev_id);

static IPU_Task_Struct_t *pgastTaskStruct[1];
static MI_BOOL            _bIrqRequested;

static int _MI_IPU_Parse_Virq(MI_U32 *pu32Virq)
{
    return MI_IPU_ParseIrq(pu32Virq, IPU_CORE_NUM);
}

static irqreturn_t MI_IPU_Isr(int irq, void *dev_id)
{
    int iVar1;
    uint32_t u32DevId;

    u32DevId = **(uint32_t **)dev_id;
    iVar1 = Hal_Ipu_GetIpuDoneIrqStat(u32DevId);
    if (iVar1 == 0)
    {
        iVar1 = Hal_Ipu_GetSwdispIrqStatus(u32DevId);
        if (iVar1 == 0)
        {
            iVar1 = Hal_Ipu_GetEndTaskIrqStat(u32DevId);
            if (iVar1 == 0)
            {
                CamOsPrintf("unknown irq, dev=%u\n",u32DevId);
            }
            else
                MI_IPU_CancelTaskDone(u32DevId);
        }
        else
            hal_swdisp_isr_handle(u32DevId);
    }
    else
        hal_ipudone_to_riscv_isr(u32DevId);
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
    int iVar1;

    pgastTaskStruct[0] = *ppastTaskStruct;
    iVar1 = _MI_IPU_Parse_Virq(pstIpuDev->au32Virq);
    if (iVar1 == 0)
        _MI_IPU_RequestIrq(pstDrvStruct,pstIpuDev->au32Virq[0]);
    return iVar1;
}

int MI_IPU_CCIF_dev_deinit(ipu_dev_t *pstIpuDev)
{
    CamOsIrqFree(pstIpuDev->au32Virq[0],pgastTaskStruct);
    return 0;
}
