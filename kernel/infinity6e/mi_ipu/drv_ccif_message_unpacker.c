#include <linux/string.h>

#include "ccif_common.h"
#include "ccif_message.h"

int drv_ccif_unpack_response(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data)
{
    ctx->channel_id = msg->rspmsg.msg_head.package_channel;
    procedure->pid = msg->rspmsg.msg_head.package_pid;
    procedure->token = msg->rspmsg.msg_head.package_token;
    *data_size = 0;
    msg->rspmsg.msg_head.package_datatype = E_DATA_TYPE_RESPONSE;
    memcpy(data + *data_size, (void *)msg->rspmsg.package_buffer, msg->rspmsg.msg_head.package_datasize);
    *data_size += msg->rspmsg.msg_head.package_datasize;

    return 0;
}
