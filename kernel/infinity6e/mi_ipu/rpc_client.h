#ifndef _RPC_CLIENT_H_
#define _RPC_CLIENT_H_

#include "ccif_common.h"
#include "ccif_message.h"

int rpc_client_invoke(ccif_context *ctx, ccif_procedure *procedure, short unsigned int param_size, void *param, message_data_type_t type);

int rpc_client_get_response(ccif_context *ctx, ccif_procedure *procedure, unsigned int *return_data_size, void *return_data);

#endif
