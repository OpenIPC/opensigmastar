#ifndef _DRV_CCIF_MESSAGE_PACKER_H_
#define _DRV_CCIF_MESSAGE_PACKER_H_

#include "ccif_message.h"

int drv_ccif_pack_bool(ccif_context ctx, ccif_procedure procedure, MI_BOOL data, ccif_message *msg);

int drv_ccif_pack_u8(ccif_context ctx, ccif_procedure procedure, unsigned char data, ccif_message *msg);

int drv_ccif_pack_s8(ccif_context ctx, ccif_procedure procedure, char data, ccif_message *msg);

int drv_ccif_pack_u16(ccif_context ctx, ccif_procedure procedure, unsigned short data, ccif_message *msg);

int drv_ccif_pack_s16(ccif_context ctx, ccif_procedure procedure, short data, ccif_message *msg);

int drv_ccif_pack_u32(ccif_context ctx, ccif_procedure procedure, unsigned int data, ccif_message *msg);

int drv_ccif_pack_s32(ccif_context ctx, ccif_procedure procedure, int data, ccif_message *msg);

int drv_ccif_pack_u64(ccif_context ctx, ccif_procedure procedure, unsigned int *data, ccif_message *msg);

int drv_ccif_pack_s64(ccif_context ctx, ccif_procedure procedure, int *data, ccif_message *msg);

int drv_ccif_pack_binary(ccif_context ctx, ccif_procedure procedure, unsigned short data_size, void *data, unsigned short *msg_num, ccif_message *msg);

int drv_ccif_pack_pointer(ccif_context ctx, ccif_procedure procedure, short data, ccif_message *msg);

int drv_ccif_pack_invoke(ccif_context ctx, ccif_procedure procedure, unsigned int data_size, void *data, unsigned int *msg_num, ccif_message *msg, message_data_type_t type);

int drv_ccif_pack_response(ccif_context ctx, ccif_procedure procedure, unsigned short data_size, void *data, unsigned short *msg_num, ccif_message *msg);

#endif
