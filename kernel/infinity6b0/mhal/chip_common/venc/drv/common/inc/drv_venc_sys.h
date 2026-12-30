#ifndef _MHAL_CHIP_COMMON_VENC_DRV_COMMON_INC_DRV_VENC_SYS_H_
#define _MHAL_CHIP_COMMON_VENC_DRV_COMMON_INC_DRV_VENC_SYS_H_

#include <linux/kobject.h>

struct _venc_rc_record
{
    unsigned int frm_idx;
    unsigned char type;
    unsigned char actual_qp;
    unsigned char enc_qp;
    unsigned int actual_bits;
    unsigned int target_bits;
    short unsigned int sse_y;
    unsigned int intra_cnt;
    unsigned int inter_cnt;
    unsigned int merge_cnt;
    unsigned int skip_cnt;
};

typedef struct _venc_rc_record venc_rc_record;

struct _venc_reg_record
{
    unsigned int reg_addr;
    short unsigned int value;
    unsigned char write;
};

typedef struct _venc_reg_record venc_reg_record;

struct _venc_attribute
{
    void *dev;
    struct kobj_attribute attr;
};

typedef struct _venc_attribute venc_attribute;

extern unsigned int g_venc_clock;

extern unsigned int clk_gating;

extern unsigned int g_venc_clock_2ndpu;

extern unsigned int g_hw_uart_enable;

extern unsigned int g_mheMinqpScaling;

extern unsigned int g_mfeMinqpScaling;

void jpe_sys_init(void *dev, const char *type);

void jpe_sys_deinit(void *dev, const char *type);

void venc_sys_init(void *dev, const char *type);

void venc_sys_deinit(void *dev, const char *type);

#endif
