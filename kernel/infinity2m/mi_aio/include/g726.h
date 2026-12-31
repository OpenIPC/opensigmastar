#ifndef _G726_H_
#define _G726_H_

struct bitstream_state_s
{
    unsigned int bitstream;
    int residue;
};

typedef struct bitstream_state_s bitstream_state_t;

typedef struct g726_state_s g726_state_t;

typedef short int (*g726_decoder_func_t)(g726_state_t *, unsigned char);

typedef unsigned char (*g726_encoder_func_t)(g726_state_t *, short int);

struct g726_state_s
{
    int rate;
    int bits_per_sample;
    int yl;
    short int yu;
    short int dms;
    short int dml;
    short int ap;
    short int a[2];
    short int b[6];
    short int pk[2];
    short int dq[6];
    short int sr[2];
    int td;
    bitstream_state_t bs;
    g726_encoder_func_t enc_func;
    g726_decoder_func_t dec_func;
};

#endif
