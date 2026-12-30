#ifndef _DRV_CCIF_MESSAGE_PACKER_H_
#define _DRV_CCIF_MESSAGE_PACKER_H_

#include "ccif_common.h"
#include "ccif_message.h"

int drv_ccif_pack_invoke(ccif_context ctx, ccif_procedure procedure, unsigned int data_size, void *data, ccif_message *msg, message_data_type_t type);

#endif
