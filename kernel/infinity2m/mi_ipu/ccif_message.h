#ifndef _CCIF_MESSAGE_H_
#define _CCIF_MESSAGE_H_

#include "ccif_common.h"
#include "mi_ipu_internal.h"

typedef enum _message_data_type_t
{
    E_DATA_TYPE_BOOL = 0,
    E_DATA_TYPE_UINT8 = 1,
    E_DATA_TYPE_SINT8 = 2,
    E_DATA_TYPE_UINT16 = 3,
    E_DATA_TYPE_SINT16 = 4,
    E_DATA_TYPE_UINT32 = 5,
    E_DATA_TYPE_SINT32 = 6,
    E_DATA_TYPE_UINT64 = 7,
    E_DATA_TYPE_SINT64 = 8,
    E_DATA_TYPE_BINARY = 9,
    E_DATA_TYPE_PTR = 10,
    E_DATA_TYPE_INVOKE = 11,
    E_DATA_TYPE_RESPONSE = 12,
} message_data_type_t;

typedef enum _message_type_t
{
    E_MSG_TYPE_TYPED_DATA = 0,
    E_MSG_TYPE_INVOKE = 1,
    E_MSG_TYPE_RAW_DATA = 2,
    E_MSG_TYPE_RESPONSE = 3,
} message_type_t;

typedef struct _message_head_t
{
    unsigned int package_channel : 8;
    unsigned int package_token : 8;
    unsigned int package_idx : 16;
    unsigned int package_pid : 8;
    unsigned int package_datatype : 8;
    unsigned int package_datasize : 16;
} message_head_t;

typedef struct _message_bool_t
{
    message_head_t msg_head;
    unsigned int package_buffer : 8;
    unsigned int package_reserve : 24;
    unsigned int package_unused[7];
} message_bool_t;

typedef struct _message_u8_t
{
    message_head_t msg_head;
    unsigned int package_buffer : 8;
    unsigned int package_reserve : 24;
    unsigned int package_unused[7];
} message_u8_t;

typedef struct _message_s8_t
{
    message_head_t msg_head;
    unsigned int package_buffer : 8;
    unsigned int package_reserve : 24;
    unsigned int package_unused[7];
} message_s8_t;

typedef struct _message_u16_t
{
    message_head_t msg_head;
    unsigned int package_buffer : 16;
    unsigned int package_reserve : 16;
    unsigned int package_unused[7];
} message_u16_t;

typedef struct _message_s16_t
{
    message_head_t msg_head;
    unsigned int package_buffer : 16;
    unsigned int package_reserve : 16;
    unsigned int package_unused[7];
} message_s16_t;

typedef struct _message_u32_t
{
    message_head_t msg_head;
    unsigned int package_buffer;
    unsigned int package_unused[7];
} message_u32_t;

typedef struct _message_s32_t
{
    message_head_t msg_head;
    unsigned int package_buffer;
    unsigned int package_unused[7];
} message_s32_t;

typedef struct _message_u64_t
{
    message_head_t msg_head;
    unsigned int package_buffer[2];
    unsigned int package_unused[6];
} message_u64_t;

typedef struct _message_s64_t
{
    message_head_t msg_head;
    unsigned int package_buffer[2];
    unsigned int package_unused[6];
} message_s64_t;

typedef struct _message_binary_t
{
    message_head_t msg_head;
    void *binary_data;
} message_binary_t;

typedef struct _message_pointer_t
{
    message_head_t msg_head;
    unsigned int package_buffer[1];
    unsigned int package_unused[7];
} message_pointer_t;

typedef struct _message_invoke_t
{
    message_head_t msg_head;
    unsigned int package_buffer[8];
} message_invoke_t;

typedef struct _message_response_t
{
    message_head_t msg_head;
    unsigned int package_buffer[8];
} message_response_t;

typedef struct _ccif_message
{
    message_type_t msg_type;
    message_data_type_t data_type;
    union
    {
        message_bool_t boolmsg;
        message_u8_t u8msg;
        message_s8_t s8msg;
        message_u16_t u16msg;
        message_s16_t s16msg;
        message_u32_t u32msg;
        message_s32_t s32msg;
        message_u64_t u64msg;
        message_s64_t s64msg;
        message_binary_t binmsg;
        message_pointer_t ptrmsg;
        message_invoke_t invkmsg;
        message_response_t rspmsg;
        ccif_package_t pkg;
    };
} ccif_message;

#endif
