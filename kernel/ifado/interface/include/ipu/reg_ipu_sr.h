#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_SR_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_SR_H_


struct _reg_ipu_sr_region
{
    volatile volatile unsigned char padding_0[64];
    union
    {
        volatile volatile unsigned char sr8_rw[32];
        volatile volatile short unsigned int sr16_rw[16];
    };
    volatile volatile unsigned char padding_1[32];
    volatile volatile unsigned int sr32_rw[32];
    volatile volatile unsigned char padding_2[256];
    union
    {
        volatile volatile unsigned int sr1v_rw[32];
        volatile volatile unsigned int sr2v_rw[32];
        volatile volatile unsigned int sr4v_rw[32];
    };
    volatile volatile unsigned char padding_3[512];
    volatile volatile unsigned int sr32_ro[16];
    volatile volatile unsigned char padding_4[320];
    volatile volatile unsigned int br32_ro[64];
};

typedef struct _reg_ipu_sr_region reg_ipu_sr_region;

#endif
