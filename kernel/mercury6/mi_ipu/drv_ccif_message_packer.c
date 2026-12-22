#include <linux/string.h>

#include "ccif_common.h"
#include "ccif_message.h"

int drv_ccif_pack_invoke(ccif_context ctx, ccif_procedure procedure, unsigned int data_size, void *data, ccif_message *msg,
                         message_data_type_t type)
{
    msg->invkmsg.msg_head.package_channel = ctx.channel_id;
    msg->invkmsg.msg_head.package_pid = procedure.pid;
    msg->invkmsg.msg_head.package_token = procedure.token;
    msg->invkmsg.msg_head.package_idx = 0;
    msg->invkmsg.msg_head.package_datatype = type;
    msg->invkmsg.msg_head.package_datasize = data_size;
    memcpy((void *)msg->invkmsg.package_buffer, data, data_size);

    return 0;
}
