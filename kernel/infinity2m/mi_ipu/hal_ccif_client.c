#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>

#include "cam_os_wrapper.h"
#include "drv_ccif_client.h"
#include "hal_ccif_client.h"

extern unsigned int CamIrqOfParseAndMap(struct device_node *dev, int index);

callback_func callback_entry[CCIF_IRQ_MAX];
dev_ccif *hal_ccif_client_dev;
static unsigned int ccif_irq;

int _hal_cpu_get_status(dev_ccif *dev)
{
    int i;
    unsigned int sts;

    sts = dev->p_ctrl->risc2cpu_irq_sts;
    for (i = 0; i < CCIF_IRQ_MAX; i++)
    {
        if ((sts & (1 << i)) == (1 << i))
            return i;
    }

    return -1;
}

int _hal_cpu_clear(dev_ccif *dev, unsigned int channel_id)
{
    dev->p_ctrl->risc2cpu_irq_clr = 1 << channel_id;

    return 0;
}

int _hal_to_riscv_trigger(dev_ccif *dev, unsigned int channel_id)
{
    dev->p_ctrl->cpu2risc_irq_set = 1 << channel_id;

    return 0;
}

int hal_ccif_cpu_irq_clear_all(dev_ccif *dev)
{
    dev->p_ctrl->cpu2risc_irq_clr = 0xffffffff;
    dev->p_ctrl->risc2cpu_irq_clr = 0xffffffff;

    return 0;
}

int cpu_sync_tx_channel_receiver(void)
{
    ccif_notifier_sync_word notifier_word;

    hal_ccif_cpu_get_tx_sync_word(hal_ccif_client_dev, &notifier_word);
    switch (notifier_word.sync_code)
    {
        case E_CCIF_SYNC_HANDSHAKE:
            if (notifier_word.sync_data == CCIF_SYNC_ACK)
            {
                hal_ccif_client_dev->e_sync_fsm = E_CCIF_SYNC_LISTENING;
                hal_ccif_client_dev->e_tx_fsm = E_CCIF_SYNC_TX_IDLE;
            }
            else
            {
                hal_ccif_client_dev->e_sync_fsm = E_CCIF_SYNC_UNDEF;
                hal_ccif_client_dev->e_tx_fsm = E_CCIF_SYNC_UNDEF;
            }
            break;
        case E_CCIF_SYNC_TX_DATA_INVALID:
            hal_ccif_client_dev->e_tx_fsm = E_CCIF_SYNC_TX_IDLE;
            break;
        default:
            break;
    }

    return 0;
}

int cpu_sync_rx_channel_receiver(void)
{
    ccif_notifier_sync_word notifier_word;

    hal_ccif_cpu_get_rx_sync_word(hal_ccif_client_dev, &notifier_word);
    switch (notifier_word.sync_code)
    {
        case E_CCIF_SYNC_HANDSHAKE:
            if (notifier_word.sync_data == CCIF_SYNC_REQUEST)
            {
                notifier_word.sync_data = CCIF_SYNC_ACK;
                notifier_word.sync_code = E_CCIF_SYNC_HANDSHAKE;
            }
            else
            {
                notifier_word.sync_data = CCIF_SYNC_NAK;
                notifier_word.sync_code = E_CCIF_SYNC_HANDSHAKE;
            }
            hal_ccif_to_riscv_rx_sync(hal_ccif_client_dev, &notifier_word);
            break;
        case E_CCIF_SYNC_RX_DATA_INVALID:
            hal_ccif_client_dev->e_rx_fsm = E_CCIF_SYNC_RX_IDLE;
            break;
        default:
            return -1;
    }

    return 0;
}

static irqreturn_t _hal_to_cpu_isr(int irq, void *dev_id)
{
    int isr_idx;
    unsigned int channel, procedure_id;
    ccif_package_t tmp_pkg;
    ccif_notifier_sync_word notifier_word;

    isr_idx = _hal_cpu_get_status(hal_ccif_client_dev);
    if (isr_idx >= 0)
    {
        _hal_cpu_clear(hal_ccif_client_dev, isr_idx);
    }
    else
    {
        CamOsPrintf("WARNING: IPU irqs(exclude riscv2cpu) were masked, pls check IPU irq to avoid potential errors\n");
        return IRQ_HANDLED;
    }

    hal_ccif_cpu_get_package(hal_ccif_client_dev, &tmp_pkg);
    channel = tmp_pkg.package_channel;
    procedure_id = tmp_pkg.package_pid;

    if (isr_idx == CCIF_RPC_CHANNEL_ID)
    {
        notifier_word.sync_code = E_CCIF_SYNC_RX_DATA_INVALID;
        notifier_word.sync_data = CCIF_SYNC_ACK;
        hal_ccif_to_riscv_rx_sync(hal_ccif_client_dev, &notifier_word);
        if (tmp_pkg.package_token == 0 || procedure_id == SET_MALLOC_REGION || procedure_id == SET_IPU_PARAMETER
            || procedure_id == GET_IPU_STATISTIC)
        {
            CamOsTsemUp(&hal_ccif_client_dev->tTsemCommon);
        }
        else if (channel >= CCIF_CHANNEL_MAX)
        {
            CamOsPrintf("error: ccif client channel(%u) is out of range\n", channel);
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
    else if (isr_idx == CCIF_SYNC_TX_CHANNEL_ID)
    {
        callback_entry[CCIF_SYNC_TX_CHANNEL_ID]();
    }
    else if (isr_idx == CCIF_SYNC_RX_CHANNEL_ID)
    {
        CamOsPrintf("shouldn't receive CCIF_SYNC_RX_CHANNEL_ID\n");
        callback_entry[CCIF_SYNC_RX_CHANNEL_ID]();
    }
    else
    {
        if (callback_entry[isr_idx])
            callback_entry[isr_idx]();
        else
            CamOsPrintf("_hal_to_cpu_isr channel is invalid\n");
    }

    return IRQ_HANDLED;
}

int hal_ccif_cpu_init(dev_ccif *dev)
{
    int ret;
    unsigned int virq;
    unsigned long irqflags = IRQF_SHARED;
    struct device_node *dev_node;
    struct platform_device *pdev;

    hal_ccif_cpu_attach_service(CCIF_SYNC_TX_CHANNEL_ID, cpu_sync_tx_channel_receiver);
    hal_ccif_cpu_attach_service(CCIF_SYNC_RX_CHANNEL_ID, cpu_sync_rx_channel_receiver);
    hal_ccif_client_dev = dev;

    dev_node = of_find_compatible_node(NULL, NULL, "sstar,dla");
    if (!dev_node)
    {
        pr_err("no neural unit in the device tree\n");
        return -ENODEV;
    }
    pdev = of_find_device_by_node(dev_node);
    virq = pdev ? CamIrqOfParseAndMap(dev_node, 0) : 0;
    if (pdev)
        put_device(&pdev->dev);
    of_node_put(dev_node);
    ret = virq ? request_irq(virq, _hal_to_cpu_isr, irqflags, "CCIF_RISC2CPU_IRQ", dev) : -ENXIO;
    if (ret != 0)
    {
        pr_err("request_irq failed\n");
        return -ENXIO;
    }
    ccif_irq = virq;

    return 0;
}

void hal_ccif_cpu_exit(dev_ccif *dev)
{
    free_irq(ccif_irq, dev);
}

int hal_ccif_cpu_attach_service(unsigned int channel_id, callback_func callback_isr)
{
    callback_entry[channel_id] = callback_isr;

    return 0;
}

int hal_ccif_to_riscv_package(dev_ccif *dev, ccif_package_t *p_pkg)
{
    *dev->p_tx_pkg = *p_pkg;
    _hal_to_riscv_trigger(dev, CCIF_RPC_CHANNEL_ID);

    return 0;
}

int hal_ccif_cpu_get_package(dev_ccif *dev, ccif_package_t *p_pkg)
{
    *p_pkg = *dev->p_rx_pkg;

    return 0;
}

int ccif_get_channel_package(dev_ccif *dev, ccif_package_t *p_pkg, MI_U32 channel)
{
    *p_pkg = *dev->all_pkg[channel];

    return 0;
}

int hal_ccif_cpu_get_tx_notify_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *p_notifier_word = *dev->p_notifier_tx_word;

    return 0;
}

int hal_ccif_cpu_get_rx_notify_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *p_notifier_word = *dev->p_notifier_rx_word;

    return 0;
}

int hal_ccif_to_riscv_tx_sync(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *dev->p_notifier_tx_word = *p_notifier_word;
    _hal_to_riscv_trigger(dev, CCIF_SYNC_TX_CHANNEL_ID);

    return 0;
}

int hal_ccif_to_riscv_rx_sync(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *dev->p_notifier_rx_word = *p_notifier_word;
    _hal_to_riscv_trigger(dev, CCIF_SYNC_RX_CHANNEL_ID);

    return 0;
}

int hal_ccif_cpu_get_tx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *p_notifier_word = *dev->p_notifier_tx_word;

    return 0;
}

int hal_ccif_cpu_get_rx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *p_notifier_word = *dev->p_notifier_rx_word;

    return 0;
}

int hal_ccif_cpu_set_tx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *dev->p_notifier_tx_word = *p_notifier_word;

    return 0;
}

int hal_ccif_cpu_set_rx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word)
{
    *dev->p_notifier_rx_word = *p_notifier_word;

    return 0;
}
