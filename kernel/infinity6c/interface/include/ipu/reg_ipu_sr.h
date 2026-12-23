#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_SR_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_SR_H_


struct _reg_ipu_sr_region
{
    volatile unsigned char sr8_rw[16];
    volatile unsigned char padding_0[48];
    volatile short unsigned int sr16_rw[16];
    volatile unsigned char padding_1[32];
    volatile unsigned int sr32_rw[32];
    volatile unsigned char padding_2[256];
    union
    {
        volatile unsigned int sr256_rw[64];
        volatile unsigned int sr256x2_rw[64];
        volatile unsigned int sr256x4_rw[64];
    };
    volatile unsigned char padding_3[384];
    volatile unsigned int sr32_ro[16];
    volatile unsigned char padding_4[320];
    volatile unsigned int br32_ro[128];
    volatile unsigned char padding_5[0];
    volatile unsigned int sr1024_risc_task[32];
};

typedef struct _reg_ipu_sr_region reg_ipu_sr_region;

#endif
