#ifndef _REG_IPU_SR_H_
#define _REG_IPU_SR_H_

typedef struct _reg_ipu_sr_region reg_ipu_sr_region;


struct _reg_ipu_sr_region
{
    volatile unsigned char padding_0[64];
    union
    {
        volatile unsigned char sr8_rw[32];
        volatile short unsigned int sr16_rw[16];
        volatile unsigned char dummy0[64];
    };
    union
    {
        volatile unsigned int sr32_rw[32];
        volatile unsigned char dummy1[384];
    };
    union
    {
        volatile unsigned int sr1v_rw[64];
        volatile unsigned int sr2v_rw[64];
        volatile unsigned int sr4v_rw[64];
        volatile unsigned char dummy2[640];
    };
    union
    {
        volatile unsigned int sr32_ro[16];
        volatile unsigned char dummy3[384];
    };
    volatile unsigned int br32_ro[64];
};

typedef struct _reg_ipu_sr_region reg_ipu_sr_region;

#endif
