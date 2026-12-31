#ifndef _CCIF_COMMON_H_
#define _CCIF_COMMON_H_

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"

#define CCIF_CHANNEL_MAX           64
#define CCIF_IRQ_MAX               32
#define CCIF_PACKAGE_BUFFER_LEN    8
#define CCIF_PACKAGE_BUFFER_SIZE   (CCIF_PACKAGE_BUFFER_LEN * 4)

/* interrupt numbers in both directions */
#define CCIF_RPC_CHANNEL_ID        0
#define CCIF_SYNC_TX_CHANNEL_ID    30
#define CCIF_SYNC_RX_CHANNEL_ID    31

/* handshake words */
#define CCIF_SYNC_REQUEST          0x10101010
#define CCIF_SYNC_ACK              0xf0f0f0f0
#define CCIF_SYNC_NAK              0x1f1f1f1f

typedef enum _ccif_host_id
{
    E_CCIF_RISCV = 0,
    E_CCIF_CPU = 1,
} ccif_host_id;

typedef enum _ccif_sync_word_type
{
    E_CCIF_SYNC_HANDSHAKE = 0,
    E_CCIF_SYNC_NOTIFY = 1,
    E_CCIF_SYNC_TX_DATA_INVALID = 2,
    E_CCIF_SYNC_TX_DATA_VALID = 3,
    E_CCIF_SYNC_RX_DATA_VALID = 4,
    E_CCIF_SYNC_RX_DATA_INVALID = 5,
} ccif_sync_word_type;

typedef enum _ccif_fsm
{
    E_CCIF_SYNC_START = 0,
    E_CCIF_SYNC_LISTENING = 1,
    E_CCIF_SYNC_IDLE = 2,
    E_CCIF_SYNC_BUSY = 3,
    E_CCIF_SYNC_STOP = 4,
    E_CCIF_SYNC_UNDEF = 5,
    E_CCIF_SYNC_TX_IDLE = 6,
    E_CCIF_SYNC_TX_BUSY = 7,
    E_CCIF_SYNC_RX_IDLE = 8,
    E_CCIF_SYNC_RX_BUSY = 9,
} ccif_fsm;

typedef struct _ccif_package_t
{
    volatile unsigned int package_channel : 8;
    volatile unsigned int package_token : 8;
    volatile unsigned int package_idx : 16;
    volatile unsigned int package_pid : 8;
    volatile unsigned int package_datatype : 8;
    volatile unsigned int package_datasize : 16;
    volatile unsigned int package_buffer[CCIF_PACKAGE_BUFFER_LEN];
} __attribute__((packed)) ccif_package_t;

typedef struct _ccif_control
{
    volatile unsigned int cpu2risc_irq_set;
    volatile unsigned int cpu2risc_irq_clr;
    volatile unsigned int cpu2risc_irq_sts;
    volatile unsigned int risc2cpu_irq_set;
    volatile unsigned int risc2cpu_irq_clr;
    volatile unsigned int risc2cpu_irq_sts;
} ccif_control;

typedef struct _ccif_notifier_sync_word
{
    volatile ccif_sync_word_type sync_code;
    volatile unsigned int sync_data;
} __attribute__((packed)) ccif_notifier_sync_word;

typedef int (*callback_func)(void);

typedef struct _dev_ccif
{
    char *name;
    void *iomem;
    CamOsTsem_t tTsemCommon;
    CamOsTsem_t *ptTsemComplete[CCIF_CHANNEL_MAX];
    volatile ccif_fsm e_sync_fsm;
    volatile ccif_fsm e_tx_fsm;
    volatile ccif_fsm e_rx_fsm;
    callback_func (*callback_entry)[CCIF_IRQ_MAX];
    ccif_host_id host_id;
    ccif_control *p_ctrl;
    ccif_package_t *p_tx_pkg;
    ccif_package_t *p_rx_pkg;
    ccif_notifier_sync_word *p_notifier_tx_word;
    ccif_notifier_sync_word *p_notifier_rx_word;
    ccif_package_t *all_pkg[CCIF_CHANNEL_MAX];
} dev_ccif;

typedef struct _ccif_context
{
    volatile unsigned char channel_id;
} ccif_context;

typedef struct _ccif_procedure
{
    volatile unsigned short pid;
    volatile unsigned char token;
} ccif_procedure;

#endif
