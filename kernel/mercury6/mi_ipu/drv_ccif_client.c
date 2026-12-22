#include <linux/string.h>

#include "mi_sys_datatype.h"
#include "ccif_common.h"
#include "ccif_message.h"
#include "mdrv_ipu.h"

dev_ccif ccif_client_dev = {
    .name = "ipu_ccif_arm_client",
    .host_id = E_CCIF_CPU,
};

static dev_ccif *p_ccif_client_dev = &ccif_client_dev;

int drv_ccif_cpu_init(void)
{
    p_ccif_client_dev->iomem = (void *)MDRV_IPU_Get_CCIF_Base();
    p_ccif_client_dev->p_ctrl = (ccif_control *)MDRV_IPU_Get_CCIF_Ctrl();
    p_ccif_client_dev->p_tx_pkg = (ccif_package_t *)MDRV_IPU_Get_CCIF_TxPkg();
    p_ccif_client_dev->p_rx_pkg = (ccif_package_t *)MDRV_IPU_Get_CCIF_TxPkg() + 1;
    memset(p_ccif_client_dev->ptTsemComplete, 0, sizeof(p_ccif_client_dev->ptTsemComplete));
    memset(p_ccif_client_dev->all_pkg, 0, sizeof(p_ccif_client_dev->all_pkg));
    hal_ccif_cpu_init(p_ccif_client_dev);

    return 0;
}

void drv_ccif_cpu_deinit(void)
{
    hal_ccif_cpu_deinit(p_ccif_client_dev);
}

static inline int drv_ccif_request_done(void)
{
    return !(p_ccif_client_dev->p_ctrl->cpu2risc_irq_sts & 1);
}

int drv_ccif_tx_send(ccif_message *msg)
{
    ccif_package_t *tmp_pkg = &msg->pkg;

    if (!drv_ccif_request_done())
        return -1;
    hal_ccif_to_riscv_package(p_ccif_client_dev, tmp_pkg);

    return 0;
}

MI_BOOL IsDevReq(IPU_Operation op)
{
    switch (op)
    {
        case SET_MALLOC_REGION:
        case SET_IPU_PARAMETER:
        case GET_IPU_STATISTIC:
        case GET_IPU_VERSION:
        case SET_IPU_LOG_MODE:
        case GET_HEAP_STAT:
            return TRUE;
        default:
            return FALSE;
    }
}

int drv_ccif_rx_receive(int channel, IPU_Operation op, ccif_message *msg)
{
    int ret;
    CamOsTsem_t *ptTsem;

    if (!IsDevReq(op))
    {
        ptTsem = p_ccif_client_dev->ptTsemComplete[channel];
        ret = CamOsTsemTimedDown(ptTsem, MI_IPU_MAX_TIMEOUT);
        if (ret == 0)
            ccif_get_channel_package(p_ccif_client_dev, &msg->pkg, channel);
    }
    else
    {
        ptTsem = &p_ccif_client_dev->tTsemCommon;
        ret = CamOsTsemTimedDown(ptTsem, MI_IPU_MAX_TIMEOUT);
        if (ret == 0)
            hal_ccif_cpu_get_package(p_ccif_client_dev, &msg->pkg);
    }

    return ret;
}

int drv_ccif_handshake(void)
{
    return CamOsTsemTimedDown(&p_ccif_client_dev->tTsemCommon, MI_IPU_BOOT_MAX_TIMEOUT);
}
