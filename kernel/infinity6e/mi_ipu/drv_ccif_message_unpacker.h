#ifndef _DRV_CCIF_MESSAGE_UNPACKER_H_
#define _DRV_CCIF_MESSAGE_UNPACKER_H_

#include "ccif_common.h"
#include "ccif_message.h"

int drv_ccif_unpack_response(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data);

#endif
