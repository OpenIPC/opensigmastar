#ifndef _DRV_CCIF_MESSAGE_UNPACKER_H_
#define _DRV_CCIF_MESSAGE_UNPACKER_H_

#include "ccif_message.h"

int drv_ccif_unpack_bool(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, MI_BOOL *data);

int drv_ccif_unpack_u8(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned char *data);

int drv_ccif_unpack_s8(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, char *data);

int drv_ccif_unpack_u16(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned short *data);

int drv_ccif_unpack_s16(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, short *data);

int drv_ccif_unpack_u32(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data);

int drv_ccif_unpack_s32(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, int *data);

int drv_ccif_unpack_u64(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data);

int drv_ccif_unpack_s64(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, int *data);

int drv_ccif_unpack_binary(ccif_message *msg, unsigned int msg_num, ccif_context *ctx, ccif_procedure *procedure, unsigned short *data_size, void *data);

int drv_ccif_unpack_pointer(ccif_message *msg, ccif_context *ctx, ccif_procedure *procedure, void **data);

int drv_ccif_unpack_invoke(ccif_message *msg, unsigned int msg_num, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data);

int drv_ccif_unpack_response(ccif_message *msg, unsigned int msg_num, ccif_context *ctx, ccif_procedure *procedure, unsigned int *data_size, void *data);

#endif
