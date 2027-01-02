#ifndef _MHAL_CHIP_COMMON_IPU_DRV_INC_MDRV_IPU_COMMON_H_
#define _MHAL_CHIP_COMMON_IPU_DRV_INC_MDRV_IPU_COMMON_H_

#define IPU_REG8(base, off)  (*(volatile unsigned char *)((base) + (off)))
#define IPU_REG16(base, off) (*(volatile unsigned short *)((base) + (off)))
#define IPU_REG32(base, off) (*(volatile unsigned int *)((base) + (off)))


struct MI_IPU_IRQ_s
{
    unsigned int irq;
    long unsigned int mask;
    long unsigned int sts;
    long unsigned int clr;
};

typedef struct MI_IPU_IRQ_s MI_IPU_IRQ_t;

struct MI_IPU_FREQ_s
{
    unsigned char high;
    unsigned char mid;
    unsigned char low;
    short unsigned int freq;
};

typedef struct MI_IPU_FREQ_s MI_IPU_FREQ_t;

static void SET_REG16_Chip(long unsigned int base, int bank, int offset, short unsigned int val);

static short unsigned int GET_REG16_Chip(long unsigned int base, int bank, int offset);

#endif
