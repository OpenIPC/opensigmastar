#include "cam_os_wrapper.h"
#include "ccif_common.h"
#include "ccif_message.h"

#define RPC_SEND_RETRY_MAX 10000

extern CamOsSpinlock_t ccif_irq_lock;

int rpc_client_invoke(ccif_context *ctx, ccif_procedure *procedure, unsigned short param_size, void *param, message_data_type_t type)
{
    int ret, check_cnt = 0;
    ccif_message msg;

    drv_ccif_pack_invoke(*ctx, *procedure, param_size, param, &msg, type);
    do
    {
        check_cnt++;
        CamOsSpinLock(&ccif_irq_lock);
        ret = drv_ccif_tx_send(&msg);
        CamOsSpinUnlock(&ccif_irq_lock);
    } while (ret && check_cnt < RPC_SEND_RETRY_MAX);
    if (check_cnt >= RPC_SEND_RETRY_MAX)
        CamOsPrintf("!!! IPU hang\n");

    return ret;
}

int rpc_client_get_response(ccif_context *ctx, ccif_procedure *procedure, unsigned int *return_data_size, void *return_data)
{
    int ret;
    ccif_message msg;

    ret = drv_ccif_rx_receive(ctx->channel_id, procedure->pid, &msg);
    if (ret == 0)
    {
        drv_ccif_unpack_response(&msg, ctx, procedure, return_data_size, return_data);
        return 0;
    }
    if (ret == CAM_OS_TIMEOUT)
    {
        CamOsPrintf("wait risc-v response timeout\n");
        return IPU_RESPONSE_TIMEOUT;
    }
    CamOsPrintf("unknown return value(%d) of CamOsTsemTimedDown\n", ret);

    return ret;
}
