#include <linux/string.h>

#include "drv_ccif_message_unpacker.h"

int drv_ccif_unpack_bool(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, MI_BOOL *data)
{
    ctx->channel_id = msg->boolmsg.msg_head.package_channel;
    procedure->pid = msg->boolmsg.msg_head.package_pid;
    procedure->token = msg->boolmsg.msg_head.package_token;
    *data = msg->boolmsg.package_buffer;

    return 0;
}

int drv_ccif_unpack_u8(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned char *data)
{
    ctx->channel_id = msg->u8msg.msg_head.package_channel;
    procedure->pid = msg->u8msg.msg_head.package_pid;
    procedure->token = msg->u8msg.msg_head.package_token;
    *data = msg->u8msg.package_buffer;

    return 0;
}

int drv_ccif_unpack_s8(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, char *data)
{
    ctx->channel_id = msg->s8msg.msg_head.package_channel;
    procedure->pid = msg->s8msg.msg_head.package_pid;
    procedure->token = msg->s8msg.msg_head.package_token;
    *data = msg->s8msg.package_buffer;

    return 0;
}

int drv_ccif_unpack_u16(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned short *data)
{
    ctx->channel_id = msg->u16msg.msg_head.package_channel;
    procedure->pid = msg->u16msg.msg_head.package_pid;
    procedure->token = msg->u16msg.msg_head.package_token;
    *data = msg->u16msg.package_buffer;

    return 0;
}

int drv_ccif_unpack_s16(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, short *data)
{
    ctx->channel_id = msg->s16msg.msg_head.package_channel;
    procedure->pid = msg->s16msg.msg_head.package_pid;
    procedure->token = msg->s16msg.msg_head.package_token;
    *data = msg->s16msg.package_buffer;

    return 0;
}

int drv_ccif_unpack_u32(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data)
{
    ctx->channel_id = msg->u32msg.msg_head.package_channel;
    procedure->pid = msg->u32msg.msg_head.package_pid;
    procedure->token = msg->u32msg.msg_head.package_token;
    *data = msg->u32msg.package_buffer;

    return 0;
}

int drv_ccif_unpack_s32(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, int *data)
{
    ctx->channel_id = msg->s32msg.msg_head.package_channel;
    procedure->pid = msg->s32msg.msg_head.package_pid;
    procedure->token = msg->s32msg.msg_head.package_token;
    *data = msg->s32msg.package_buffer;

    return 0;
}

int drv_ccif_unpack_u64(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data)
{
    ctx->channel_id = msg->u64msg.msg_head.package_channel;
    procedure->pid = msg->u64msg.msg_head.package_pid;
    procedure->token = msg->u64msg.msg_head.package_token;
    data[0] = msg->u64msg.package_buffer[0];
    data[1] = msg->u64msg.package_buffer[1];

    return 0;
}

int drv_ccif_unpack_s64(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, int *data)
{
    ctx->channel_id = msg->s64msg.msg_head.package_channel;
    procedure->pid = msg->s64msg.msg_head.package_pid;
    procedure->token = msg->s64msg.msg_head.package_token;
    data[0] = msg->s64msg.package_buffer[0];
    data[1] = msg->s64msg.package_buffer[1];

    return 0;
}

int drv_ccif_unpack_binary(ccif_message *msg, unsigned int msg_num, ccif_context *ctx, ccif_procedure *procedure, unsigned short *data_size, void *data)
{
    unsigned int i;

    ctx->channel_id = msg->invkmsg.msg_head.package_channel;
    procedure->pid = msg->invkmsg.msg_head.package_pid;
    procedure->token = msg->invkmsg.msg_head.package_token;
    *data_size = 0;
    for (i = 0; i < msg_num; i++)
    {
        msg[i].invkmsg.msg_head.package_datatype = E_DATA_TYPE_BINARY;
        memcpy(data + *data_size, msg[i].invkmsg.package_buffer, msg[i].invkmsg.msg_head.package_datasize);
        *data_size += msg[i].invkmsg.msg_head.package_datasize;
    }

    return 0;
}

int drv_ccif_unpack_pointer(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, void **data)
{
    ctx->channel_id = msg->ptrmsg.msg_head.package_channel;
    procedure->pid = msg->ptrmsg.msg_head.package_pid;
    procedure->token = msg->ptrmsg.msg_head.package_token;
    *data = msg->ptrmsg.package_buffer;

    return 0;
}

int drv_ccif_unpack_invoke(ccif_message *msg, unsigned int msg_num, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data)
{
    unsigned int i;

    ctx->channel_id = msg->invkmsg.msg_head.package_channel;
    procedure->pid = msg->invkmsg.msg_head.package_pid;
    procedure->token = msg->invkmsg.msg_head.package_token;
    *data_size = 0;
    for (i = 0; i < msg_num; i++)
    {
        msg[i].invkmsg.msg_head.package_datatype = E_DATA_TYPE_INVOKE;
        memcpy(data + *data_size, msg[i].invkmsg.package_buffer, msg[i].invkmsg.msg_head.package_datasize);
        *data_size += msg[i].invkmsg.msg_head.package_datasize;
    }

    return 0;
}

int drv_ccif_unpack_response(ccif_message *msg, unsigned int msg_num, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data)
{
    unsigned int i;

    ctx->channel_id = msg->rspmsg.msg_head.package_channel;
    procedure->pid = msg->rspmsg.msg_head.package_pid;
    procedure->token = msg->rspmsg.msg_head.package_token;
    *data_size = 0;
    for (i = 0; i < msg_num; i++)
    {
        unsigned int size = msg[i].rspmsg.msg_head.package_datasize;

        if (size > CCIF_PACKAGE_BUFFER_SIZE)
            size = CCIF_PACKAGE_BUFFER_SIZE;
        msg[i].rspmsg.msg_head.package_datatype = E_DATA_TYPE_RESPONSE;
        memcpy(data + *data_size, msg[i].rspmsg.package_buffer, size);
        *data_size += size;
    }

    return 0;
}
