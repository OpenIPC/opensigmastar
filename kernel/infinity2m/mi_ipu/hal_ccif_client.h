#ifndef _HAL_CCIF_CLIENT_H_
#define _HAL_CCIF_CLIENT_H_

#include "ccif_common.h"

extern callback_func callback_entry[CCIF_IRQ_MAX];

int _hal_cpu_get_status(dev_ccif *dev);

int _hal_cpu_clear(dev_ccif *dev, unsigned int channel_id);

int _hal_to_riscv_trigger(dev_ccif *dev, unsigned int channel_id);

int hal_ccif_cpu_irq_clear_all(dev_ccif *dev);

int hal_ccif_cpu_init(dev_ccif *dev);

void hal_ccif_cpu_exit(dev_ccif *dev);

int hal_ccif_cpu_attach_service(unsigned int channel_id, callback_func callback_isr);

int hal_ccif_to_riscv_package(dev_ccif *dev, ccif_package_t *p_pkg);

int hal_ccif_cpu_get_package(dev_ccif *dev, ccif_package_t *p_pkg);

int ccif_get_channel_package(dev_ccif *dev, ccif_package_t *p_pkg, MI_U32 channel);

int hal_ccif_to_riscv_tx_sync(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_to_riscv_rx_sync(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_cpu_get_tx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_cpu_get_rx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_cpu_get_tx_notify_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_cpu_get_rx_notify_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_cpu_set_tx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

int hal_ccif_cpu_set_rx_sync_word(dev_ccif *dev, ccif_notifier_sync_word *p_notifier_word);

#endif
