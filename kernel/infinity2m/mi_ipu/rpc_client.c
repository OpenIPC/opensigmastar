#include "cam_os_wrapper.h"
#include "drv_ccif_client.h"
#include "drv_ccif_message_packer.h"
#include "drv_ccif_message_unpacker.h"
#include "rpc_client.h"

extern CamOsMutex_t ccif_send_mutex;

int rpc_client_invoke(ccif_context *ctx, ccif_procedure *procedure, unsigned short param_size, void *param, message_data_type_t type)
{
    int ret;
    unsigned int msg_num;
    ccif_message msg;

    drv_ccif_pack_invoke(*ctx, *procedure, param_size, param, &msg_num, &msg, type);
    CamOsMutexLock(&ccif_send_mutex);
    ret = drv_ccif_tx_send(msg_num, &msg);
    CamOsMutexUnlock(&ccif_send_mutex);

    return ret;
}

int rpc_client_get_response(ccif_context *ctx, ccif_procedure *procedure, unsigned int *return_data_size, void *return_data)
{
    int ret;
    unsigned int msg_num;
    ccif_message msg;

    ret = drv_ccif_rx_receive(ctx->channel_id, procedure->pid, &msg, &msg_num);
    if (ret == 0)
        drv_ccif_unpack_response(&msg, msg_num, ctx, procedure, return_data_size, return_data);
    else if (ret == CAM_OS_TIMEOUT)
        CamOsPrintf("wait risc-v response timeout\n");
    else
        CamOsPrintf("unknown return value(%d) of CamOsTsemTimedDown\n", ret);

    return ret;
}
