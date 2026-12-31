#ifndef _DRV_CCIF_CLIENT_H_
#define _DRV_CCIF_CLIENT_H_

#include "ccif_common.h"
#include "ccif_message.h"

extern dev_ccif ccif_client_dev;

int drv_ccif_cpu_init(unsigned int u32VirtRiuBase);

int drv_ccif_tx_send(unsigned int msg_num, ccif_message *msg);

int drv_ccif_rx_receive(int channel, IPU_Operation op, ccif_message *msg, unsigned int *msg_num);

int drv_ccif_handshake(void);

int dev_ccif_register_callback(unsigned int channel_id, callback_func service_isr);

int drv_ccif_close(ccif_context *ctx);

int drv_ccif_deinit(void);

int drv_ccif_sync_server(void);

#endif
