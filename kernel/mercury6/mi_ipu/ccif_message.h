#ifndef _CCIF_MESSAGE_H_
#define _CCIF_MESSAGE_H_

#include "mi_ipu_common.h"
#include "ccif_common.h"

typedef enum _message_data_type_t
{
    E_DATA_TYPE_BOOL,
    E_DATA_TYPE_UINT8,
    E_DATA_TYPE_SINT8,
    E_DATA_TYPE_UINT16,
    E_DATA_TYPE_SINT16,
    E_DATA_TYPE_UINT32,
    E_DATA_TYPE_SINT32,
    E_DATA_TYPE_UINT64,
    E_DATA_TYPE_SINT64,
    E_DATA_TYPE_BINARY,
    E_DATA_TYPE_PTR,
    E_DATA_TYPE_INVOKE,
    E_DATA_TYPE_RESPONSE,
} message_data_type_t;

typedef enum _message_type_t
{
    E_MSG_TYPE_TYPED_DATA,
    E_MSG_TYPE_INVOKE,
    E_MSG_TYPE_RAW_DATA,
    E_MSG_TYPE_RESPONSE,
} message_type_t;

struct _message_head_t
{
    volatile unsigned int package_channel : 8;
    volatile unsigned int package_token : 8;
    volatile unsigned int package_idx : 16;
    volatile unsigned int package_pid : 8;
    volatile unsigned int package_datatype : 8;
    volatile unsigned int package_datasize : 16;
};

typedef struct _message_head_t message_head_t;

struct _message_invoke_t
{
    message_head_t msg_head;
    volatile unsigned int package_buffer[CCIF_PACKAGE_BUFFER_LEN];
};

typedef struct _message_invoke_t message_invoke_t;

struct _message_response_t
{
    message_head_t msg_head;
    volatile unsigned int package_buffer[CCIF_PACKAGE_BUFFER_LEN];
};

typedef struct _message_response_t message_response_t;

struct _ccif_message
{
    message_type_t msg_type;
    message_data_type_t data_type;
    union
    {
        message_invoke_t invkmsg;
        message_response_t rspmsg;
        ccif_package_t pkg;
    };
};

typedef struct _ccif_message ccif_message;

int drv_ccif_cpu_init(void);

void drv_ccif_cpu_deinit(void);

int drv_ccif_tx_send(ccif_message *msg);

MI_BOOL IsDevReq(IPU_Operation op);

int drv_ccif_rx_receive(int channel, IPU_Operation op, ccif_message *msg);

int drv_ccif_handshake(void);

int drv_ccif_pack_invoke(ccif_context ctx, ccif_procedure procedure, unsigned int data_size, void *data, ccif_message *msg,
                         message_data_type_t type);

int drv_ccif_unpack_response(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data);

int rpc_client_invoke(ccif_context *ctx, ccif_procedure *procedure, unsigned short param_size, void *param, message_data_type_t type);

int rpc_client_get_response(ccif_context *ctx, ccif_procedure *procedure, unsigned int *return_data_size, void *return_data);

#endif
