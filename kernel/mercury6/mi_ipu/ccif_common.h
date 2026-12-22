#ifndef _CCIF_COMMON_H_
#define _CCIF_COMMON_H_

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"

#define CCIF_CHANNEL_MAX           48
#define CCIF_PACKAGE_BUFFER_LEN    8
#define IPU_RESPONSE_TIMEOUT       0x400

typedef enum _ccif_host_id
{
    E_CCIF_RISCV,
    E_CCIF_CPU,
} ccif_host_id;

struct _ccif_package_t
{
    volatile unsigned int package_channel : 8;
    volatile unsigned int package_token : 8;
    volatile unsigned int package_idx : 16;
    volatile unsigned int package_pid : 8;
    volatile unsigned int package_datatype : 8;
    volatile unsigned int package_datasize : 16;
    volatile unsigned int package_buffer[CCIF_PACKAGE_BUFFER_LEN];
} __attribute__((packed));

typedef struct _ccif_package_t ccif_package_t;

struct _ccif_control
{
    volatile unsigned int cpu2risc_irq_set;
    volatile unsigned int cpu2risc_irq_clr;
    volatile unsigned int cpu2risc_irq_sts;
    volatile unsigned int risc2cpu_irq_set;
    volatile unsigned int risc2cpu_irq_clr;
    volatile unsigned int risc2cpu_irq_sts;
};

typedef struct _ccif_control ccif_control;

struct _dev_ccif
{
    char *name;
    void *iomem;
    CamOsTsem_t tTsemCommon;
    CamOsTsem_t *ptTsemComplete[CCIF_CHANNEL_MAX];
    ccif_host_id host_id;
    ccif_control *p_ctrl;
    ccif_package_t *p_tx_pkg;
    ccif_package_t *p_rx_pkg;
    ccif_package_t *all_pkg[CCIF_CHANNEL_MAX];
};

typedef struct _dev_ccif dev_ccif;

struct _ccif_context
{
    volatile unsigned char channel_id;
};

typedef struct _ccif_context ccif_context;

struct _ccif_procedure
{
    volatile unsigned short pid;
    volatile unsigned char token;
};

typedef struct _ccif_procedure ccif_procedure;

int _hal_cpu_get_status(dev_ccif *dev);

void _hal_cpu_clear(dev_ccif *dev, unsigned int channel_id);

void _hal_to_riscv_trigger(dev_ccif *dev, unsigned int channel_id);

int hal_ccif_cpu_init(dev_ccif *dev);

void hal_ccif_cpu_deinit(dev_ccif *dev);

void hal_ccif_to_riscv_package(dev_ccif *dev, ccif_package_t *p_pkg);

void hal_ccif_cpu_get_package(dev_ccif *dev, ccif_package_t *p_pkg);

int ccif_get_channel_package(dev_ccif *dev, ccif_package_t *p_pkg, MI_U32 channel);

void hal_notify_riscv_dump_stack(dev_ccif *dev);

#endif
