#include <linux/jiffies.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_print.h"
#include "drv_ccif_client.h"
#include "hal_ccif_client.h"

#define CCIF_REG_OFFSET            0x410000
#define CCIF_TX_PKG_OFFSET         0x18
#define CCIF_RX_PKG_OFFSET         0x40
#define CCIF_TX_WORD_OFFSET        0x68
#define CCIF_RX_WORD_OFFSET        0x70

#define CCIF_HANDSHAKE_TIMEOUT     30000
#define CCIF_RESPONSE_TIMEOUT      600000

dev_ccif ccif_client_dev = {
    .name = "ipu_ccif_arm_client",
    .e_sync_fsm = E_CCIF_SYNC_LISTENING,
    .e_tx_fsm = E_CCIF_SYNC_TX_IDLE,
    .host_id = E_CCIF_CPU,
};

static dev_ccif *p_ccif_client_dev = &ccif_client_dev;

int drv_ccif_cpu_init(unsigned int u32VirtRiuBase)
{
    MI_COMMON_Print("drv_ccif_cpu_init :%x\n ", u32VirtRiuBase);
    p_ccif_client_dev->iomem = (void *)(u32VirtRiuBase + CCIF_REG_OFFSET);
    p_ccif_client_dev->p_ctrl = (ccif_control *)p_ccif_client_dev->iomem;
    p_ccif_client_dev->p_tx_pkg = (ccif_package_t *)(p_ccif_client_dev->iomem + CCIF_TX_PKG_OFFSET);
    p_ccif_client_dev->p_rx_pkg = (ccif_package_t *)(p_ccif_client_dev->iomem + CCIF_RX_PKG_OFFSET);
    p_ccif_client_dev->p_notifier_tx_word = (ccif_notifier_sync_word *)(p_ccif_client_dev->iomem + CCIF_TX_WORD_OFFSET);
    p_ccif_client_dev->p_notifier_rx_word = (ccif_notifier_sync_word *)(p_ccif_client_dev->iomem + CCIF_RX_WORD_OFFSET);
    memset(p_ccif_client_dev->ptTsemComplete, 0, sizeof(p_ccif_client_dev->ptTsemComplete));
    memset(p_ccif_client_dev->all_pkg, 0, sizeof(p_ccif_client_dev->all_pkg));

    return hal_ccif_cpu_init(p_ccif_client_dev);
}

static int drv_ccif_wait_tx_idle(void)
{
    unsigned long end = jiffies + msecs_to_jiffies(CCIF_HANDSHAKE_TIMEOUT);

    while (p_ccif_client_dev->e_tx_fsm != E_CCIF_SYNC_TX_IDLE)
    {
        if (time_after(jiffies, end))
        {
            CamOsPrintf("wait risc-v to take a message timeout\n");
            return -1;
        }
        CamOsUsSleep(20);
    }

    return 0;
}

int drv_ccif_tx_send(unsigned int msg_num, ccif_message *msg)
{
    unsigned int i;
    ccif_package_t *tmp_pkg;

    for (i = 0; i < msg_num; i++)
    {
        tmp_pkg = &msg[i].pkg;
        if (drv_ccif_wait_tx_idle())
            return -1;
        p_ccif_client_dev->e_tx_fsm = E_CCIF_SYNC_TX_BUSY;
        hal_ccif_to_riscv_package(p_ccif_client_dev, tmp_pkg);
    }

    return 0;
}

int drv_ccif_rx_receive(int channel, IPU_Operation op, ccif_message *msg, unsigned int *msg_num)
{
    int ret;
    CamOsTsem_t *ptTsem;

    if (op == SET_MALLOC_REGION || op == SET_IPU_PARAMETER || op == GET_IPU_STATISTIC)
        ptTsem = &p_ccif_client_dev->tTsemCommon;
    else
        ptTsem = p_ccif_client_dev->ptTsemComplete[channel];
    ret = CamOsTsemTimedDown(ptTsem, CCIF_RESPONSE_TIMEOUT);
    if (ret == 0)
    {
        if (op == SET_MALLOC_REGION || op == SET_IPU_PARAMETER || op == GET_IPU_STATISTIC)
            hal_ccif_cpu_get_package(p_ccif_client_dev, &msg->pkg);
        else
            ccif_get_channel_package(p_ccif_client_dev, &msg->pkg, channel);
        *msg_num = 1;
    }

    return ret;
}

int drv_ccif_handshake(void)
{
    return CamOsTsemTimedDown(&p_ccif_client_dev->tTsemCommon, CCIF_HANDSHAKE_TIMEOUT);
}

int dev_ccif_register_callback(unsigned int channel_id, callback_func service_isr)
{
    return hal_ccif_cpu_attach_service(channel_id, service_isr);
}

int drv_ccif_close(ccif_context *ctx)
{
    return 0;
}

int drv_ccif_deinit(void)
{
    return 0;
}

int drv_ccif_sync_server(void)
{
    ccif_notifier_sync_word notifier_word;

    notifier_word.sync_code = E_CCIF_SYNC_HANDSHAKE;
    notifier_word.sync_data = CCIF_SYNC_REQUEST;
    hal_ccif_to_riscv_tx_sync(p_ccif_client_dev, &notifier_word);

    return drv_ccif_wait_tx_idle();
}
