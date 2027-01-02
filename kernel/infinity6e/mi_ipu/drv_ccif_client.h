#ifndef _DRV_CCIF_CLIENT_H_
#define _DRV_CCIF_CLIENT_H_

#include "ccif_message.h"
#include "mi_ipu_common.h"

int drv_ccif_cpu_init(void);

int drv_ccif_tx_send(ccif_message *msg);

int drv_ccif_rx_receive(int channel, IPU_Operation op, ccif_message *msg);

int drv_ccif_handshake(void);

#endif
