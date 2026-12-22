#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include "cam_os_wrapper.h"
#include "ccif_common.h"
#include "ccif_message.h"
#include "mdrv_ipu.h"
#include "mi_ipu_internal.h"

#define CCIF_IRQ_MAX            32
#define CCIF_IRQ_RESPONSE       0
#define CCIF_IRQ_STACK_INFO     1
#define CCIF_IRQ_STACK_OVERFLOW 2

extern MI_IPU_FreeRTOS_Info_t g_stFreeRTOS_Info;

dev_ccif *hal_ccif_client_dev;
static unsigned int hal_ccif_virq;

int _hal_cpu_get_status(dev_ccif *dev)
{
    unsigned int i, sts;

    sts = dev->p_ctrl->risc2cpu_irq_sts;
    for (i = 0; i < CCIF_IRQ_MAX; i++)
    {
        if (sts & (1 << i))
            return i;
    }

    return -1;
}

void _hal_cpu_clear(dev_ccif *dev, unsigned int channel_id)
{
    dev->p_ctrl->risc2cpu_irq_clr = 1 << channel_id;
}

void _hal_to_riscv_trigger(dev_ccif *dev, unsigned int channel_id)
{
    dev->p_ctrl->cpu2risc_irq_set = 1 << channel_id;
}

static irqreturn_t _hal_to_cpu_isr(int irq, void *dev_id)
{
    int isr_idx;
    unsigned int channel, procedure_id;
    ccif_package_t tmp_pkg;

    isr_idx = _hal_cpu_get_status(hal_ccif_client_dev);
    if (isr_idx < 0)
    {
        CamOsPrintf("WARNING: IPU irqs(exclude riscv2cpu) were masked, pls check IPU irq to avoid potential errors\n");
        MDRV_IPU_clr_irq();
        return IRQ_HANDLED;
    }

    hal_ccif_cpu_get_package(hal_ccif_client_dev, &tmp_pkg);
    channel = tmp_pkg.package_channel;
    procedure_id = tmp_pkg.package_pid;
    _hal_cpu_clear(hal_ccif_client_dev, isr_idx);

    if (isr_idx == CCIF_IRQ_RESPONSE)
    {
        if (tmp_pkg.package_token == 0 || IsDevReq(procedure_id))
        {
            CamOsTsemUp(&hal_ccif_client_dev->tTsemCommon);
        }
        else
        {
            if (hal_ccif_client_dev->all_pkg[channel])
                *hal_ccif_client_dev->all_pkg[channel] = tmp_pkg;
            else
                CamOsPrintf("error: ccif client channel(%u) package space isn't exist\n", channel);
            if (hal_ccif_client_dev->ptTsemComplete[channel])
                CamOsTsemUp(hal_ccif_client_dev->ptTsemComplete[channel]);
            else
                CamOsPrintf("error: ccif client complete[%u] isn't exist\n", channel);
        }
    }
    else if (isr_idx == CCIF_IRQ_STACK_INFO)
    {
        g_stFreeRTOS_Info.TCBOffset = tmp_pkg.package_buffer[0];
        g_stFreeRTOS_Info.EndOfStackOffset = tmp_pkg.package_buffer[1];
        g_stFreeRTOS_Info.u32TopStack = tmp_pkg.package_buffer[2];
    }
    else if (isr_idx == CCIF_IRQ_STACK_OVERFLOW)
    {
        CamOsPrintf("IPU stack overflow, sp:%x\n", tmp_pkg.package_buffer[0]);
    }
    else
    {
        CamOsPrintf("_hal_to_cpu_isr invalid isr %d\n", isr_idx);
    }

    return IRQ_HANDLED;
}

int hal_ccif_cpu_init(dev_ccif *dev)
{
    int ret;
    unsigned int virq;
    unsigned int irqflags = IRQF_SHARED;
    struct device_node *dev_node;
    struct platform_device *pdev;

    hal_ccif_client_dev = dev;

    dev_node = of_find_compatible_node(NULL, NULL, "sstar,dla");
    if (!dev_node)
        return -1;

    pdev = of_find_device_by_node(dev_node);
    if (!pdev)
    {
        CamOsPrintf("fail to find dla device node\n");
        return -1;
    }

    virq = irq_of_parse_and_map(pdev->dev.of_node, 0);
    ret = request_irq(virq, _hal_to_cpu_isr, irqflags, "CCIF_RISC2CPU_IRQ", dev);
    if (ret != 0)
    {
        CamOsPrintf("request_irq failed\n");
        return -ENXIO;
    }
    hal_ccif_virq = virq;

    return 0;
}

void hal_ccif_cpu_deinit(dev_ccif *dev)
{
    if (hal_ccif_virq)
    {
        free_irq(hal_ccif_virq, dev);
        hal_ccif_virq = 0;
    }
}

void hal_ccif_to_riscv_package(dev_ccif *dev, ccif_package_t *p_pkg)
{
    *dev->p_tx_pkg = *p_pkg;
    _hal_to_riscv_trigger(dev, 0);
}

void hal_ccif_cpu_get_package(dev_ccif *dev, ccif_package_t *p_pkg)
{
    *p_pkg = *dev->p_rx_pkg;
}

int ccif_get_channel_package(dev_ccif *dev, ccif_package_t *p_pkg, MI_U32 channel)
{
    *p_pkg = *dev->all_pkg[channel];
    return 0;
}

void hal_notify_riscv_dump_stack(dev_ccif *dev)
{
    _hal_to_riscv_trigger(dev, 1);
}
