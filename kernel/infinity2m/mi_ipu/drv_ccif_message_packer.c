#include <linux/string.h>

#include "drv_ccif_message_packer.h"

int drv_ccif_pack_bool(ccif_context ctx, ccif_procedure procedure, MI_BOOL data, ccif_message *msg)
{
    msg->boolmsg.msg_head.package_channel = ctx.channel_id;
    msg->boolmsg.msg_head.package_pid = procedure.pid;
    msg->boolmsg.msg_head.package_idx = 0;
    msg->boolmsg.msg_head.package_datatype = E_DATA_TYPE_BOOL;
    msg->boolmsg.msg_head.package_datasize = 1;
    msg->boolmsg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_u8(ccif_context ctx, ccif_procedure procedure, unsigned char data, ccif_message *msg)
{
    msg->u8msg.msg_head.package_channel = ctx.channel_id;
    msg->u8msg.msg_head.package_pid = procedure.pid;
    msg->u8msg.msg_head.package_idx = 0;
    msg->u8msg.msg_head.package_datatype = E_DATA_TYPE_UINT8;
    msg->u8msg.msg_head.package_datasize = 1;
    msg->u8msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_s8(ccif_context ctx, ccif_procedure procedure, char data, ccif_message *msg)
{
    msg->s8msg.msg_head.package_channel = ctx.channel_id;
    msg->s8msg.msg_head.package_pid = procedure.pid;
    msg->s8msg.msg_head.package_idx = 0;
    msg->s8msg.msg_head.package_datatype = E_DATA_TYPE_SINT8;
    msg->s8msg.msg_head.package_datasize = 1;
    msg->s8msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_u16(ccif_context ctx, ccif_procedure procedure, unsigned short data, ccif_message *msg)
{
    msg->u16msg.msg_head.package_channel = ctx.channel_id;
    msg->u16msg.msg_head.package_pid = procedure.pid;
    msg->u16msg.msg_head.package_idx = 0;
    msg->u16msg.msg_head.package_datatype = E_DATA_TYPE_UINT16;
    msg->u16msg.msg_head.package_datasize = 2;
    msg->u16msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_s16(ccif_context ctx, ccif_procedure procedure, short data, ccif_message *msg)
{
    msg->s16msg.msg_head.package_channel = ctx.channel_id;
    msg->s16msg.msg_head.package_pid = procedure.pid;
    msg->s16msg.msg_head.package_idx = 0;
    msg->s16msg.msg_head.package_datatype = E_DATA_TYPE_SINT16;
    msg->s16msg.msg_head.package_datasize = 2;
    msg->s16msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_u32(ccif_context ctx, ccif_procedure procedure, unsigned int data, ccif_message *msg)
{
    msg->u32msg.msg_head.package_channel = ctx.channel_id;
    msg->u32msg.msg_head.package_pid = procedure.pid;
    msg->u32msg.msg_head.package_idx = 0;
    msg->u32msg.msg_head.package_datatype = E_DATA_TYPE_UINT32;
    msg->u32msg.msg_head.package_datasize = 4;
    msg->u32msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_s32(ccif_context ctx, ccif_procedure procedure, int data, ccif_message *msg)
{
    msg->s32msg.msg_head.package_channel = ctx.channel_id;
    msg->s32msg.msg_head.package_pid = procedure.pid;
    msg->s32msg.msg_head.package_idx = 0;
    msg->s32msg.msg_head.package_datatype = E_DATA_TYPE_SINT32;
    msg->s32msg.msg_head.package_datasize = 4;
    msg->s32msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_u64(ccif_context ctx, ccif_procedure procedure, unsigned int *data, ccif_message *msg)
{
    msg->u64msg.msg_head.package_channel = ctx.channel_id;
    msg->u64msg.msg_head.package_pid = procedure.pid;
    msg->u64msg.msg_head.package_idx = 0;
    msg->u64msg.msg_head.package_datatype = E_DATA_TYPE_UINT64;
    msg->u64msg.msg_head.package_datasize = 8;
    msg->u64msg.package_buffer[0] = data[0];
    msg->u64msg.package_buffer[1] = data[1];

    return 0;
}

int drv_ccif_pack_s64(ccif_context ctx, ccif_procedure procedure, int *data, ccif_message *msg)
{
    msg->s64msg.msg_head.package_channel = ctx.channel_id;
    msg->s64msg.msg_head.package_pid = procedure.pid;
    msg->s64msg.msg_head.package_idx = 0;
    msg->s64msg.msg_head.package_datatype = E_DATA_TYPE_SINT64;
    msg->s64msg.msg_head.package_datasize = 8;
    msg->s64msg.package_buffer[0] = data[0];
    msg->s64msg.package_buffer[1] = data[1];

    return 0;
}

int drv_ccif_pack_binary(ccif_context ctx, ccif_procedure procedure, unsigned short data_size, void *data, unsigned short *msg_num, ccif_message *msg)
{
    int i;
    unsigned short num;

    num = data_size / CCIF_PACKAGE_BUFFER_SIZE;
    for (i = 0; i < num; i++)
    {
        msg[i].invkmsg.msg_head.package_channel = ctx.channel_id;
        msg[i].invkmsg.msg_head.package_token = procedure.token;
        msg[i].invkmsg.msg_head.package_pid = procedure.pid;
        msg[i].invkmsg.msg_head.package_idx = i;
        msg[i].invkmsg.msg_head.package_datatype = E_DATA_TYPE_PTR;
        msg[i].invkmsg.msg_head.package_datasize = CCIF_PACKAGE_BUFFER_SIZE;
        memcpy(msg[i].invkmsg.package_buffer, data + i * CCIF_PACKAGE_BUFFER_SIZE, CCIF_PACKAGE_BUFFER_SIZE);
    }

    if (data_size % CCIF_PACKAGE_BUFFER_SIZE)
    {
        *msg_num = num + 1;
        msg[num].invkmsg.msg_head.package_channel = ctx.channel_id;
        msg[num].invkmsg.msg_head.package_pid = procedure.pid;
        msg[num].invkmsg.msg_head.package_token = procedure.token;
        msg[num].invkmsg.msg_head.package_idx = num;
        msg[num].invkmsg.msg_head.package_datatype = E_DATA_TYPE_BINARY;
        msg[num].invkmsg.msg_head.package_datasize = data_size % CCIF_PACKAGE_BUFFER_SIZE;
        memcpy(msg[num].invkmsg.package_buffer, data + num * CCIF_PACKAGE_BUFFER_SIZE, CCIF_PACKAGE_BUFFER_SIZE);
    }
    else
    {
        *msg_num = num;
    }

    return 0;
}

int drv_ccif_pack_pointer(ccif_context ctx, ccif_procedure procedure, short data, ccif_message *msg)
{
    msg->ptrmsg.msg_head.package_channel = ctx.channel_id;
    msg->ptrmsg.msg_head.package_token = procedure.token;
    msg->ptrmsg.msg_head.package_pid = procedure.pid;
    msg->ptrmsg.msg_head.package_idx = 0;
    msg->ptrmsg.msg_head.package_datatype = E_DATA_TYPE_PTR;
    msg->ptrmsg.msg_head.package_datasize = sizeof(void *);
    msg->u8msg.package_buffer = data;

    return 0;
}

int drv_ccif_pack_invoke(ccif_context ctx, ccif_procedure procedure, unsigned int data_size, void *data, unsigned int *msg_num, ccif_message *msg, message_data_type_t type)
{
    unsigned int i, num;

    num = data_size / CCIF_PACKAGE_BUFFER_SIZE;
    for (i = 0; i < num; i++)
    {
        msg[i].invkmsg.msg_head.package_channel = ctx.channel_id;
        msg[i].invkmsg.msg_head.package_token = procedure.token;
        msg[i].invkmsg.msg_head.package_pid = procedure.pid;
        msg[i].invkmsg.msg_head.package_idx = i;
        msg[i].invkmsg.msg_head.package_datatype = type;
        msg[i].invkmsg.msg_head.package_datasize = CCIF_PACKAGE_BUFFER_SIZE;
        memcpy(msg[i].invkmsg.package_buffer, data + i * CCIF_PACKAGE_BUFFER_SIZE, CCIF_PACKAGE_BUFFER_SIZE);
    }

    if (data_size % CCIF_PACKAGE_BUFFER_SIZE)
    {
        *msg_num = i + 1;
        msg[i].invkmsg.msg_head.package_channel = ctx.channel_id;
        msg[i].invkmsg.msg_head.package_pid = procedure.pid;
        msg[i].invkmsg.msg_head.package_token = procedure.token;
        msg[i].invkmsg.msg_head.package_idx = i;
        msg[i].invkmsg.msg_head.package_datatype = type;
        msg[i].invkmsg.msg_head.package_datasize = data_size % CCIF_PACKAGE_BUFFER_SIZE;
        memcpy(msg[i].invkmsg.package_buffer, data + i * CCIF_PACKAGE_BUFFER_SIZE, CCIF_PACKAGE_BUFFER_SIZE);
    }
    else
    {
        *msg_num = i;
    }

    return 0;
}

int drv_ccif_pack_response(ccif_context ctx, ccif_procedure procedure, unsigned short data_size, void *data, unsigned short *msg_num, ccif_message *msg)
{
    int i;
    unsigned short num;

    num = data_size / CCIF_PACKAGE_BUFFER_SIZE;
    for (i = 0; i < num; i++)
    {
        msg[i].rspmsg.msg_head.package_channel = ctx.channel_id;
        msg[i].rspmsg.msg_head.package_token = procedure.token;
        msg[i].rspmsg.msg_head.package_pid = procedure.pid;
        msg[i].rspmsg.msg_head.package_idx = i;
        msg[i].rspmsg.msg_head.package_datatype = E_DATA_TYPE_PTR;
        msg[i].rspmsg.msg_head.package_datasize = CCIF_PACKAGE_BUFFER_SIZE;
        memcpy(msg[i].rspmsg.package_buffer, data + i * CCIF_PACKAGE_BUFFER_SIZE, CCIF_PACKAGE_BUFFER_SIZE);
    }

    if (data_size % CCIF_PACKAGE_BUFFER_SIZE)
    {
        *msg_num = num + 1;
        msg[num].rspmsg.msg_head.package_channel = ctx.channel_id;
        msg[num].rspmsg.msg_head.package_token = procedure.token;
        msg[num].rspmsg.msg_head.package_pid = procedure.pid;
        msg[num].rspmsg.msg_head.package_idx = num;
        msg[num].rspmsg.msg_head.package_datatype = E_DATA_TYPE_RESPONSE;
        msg[num].rspmsg.msg_head.package_datasize = data_size % CCIF_PACKAGE_BUFFER_SIZE;
        memcpy(msg[num].rspmsg.package_buffer, data + num * CCIF_PACKAGE_BUFFER_SIZE, CCIF_PACKAGE_BUFFER_SIZE);
    }
    else
    {
        *msg_num = num;
    }

    return 0;
}
