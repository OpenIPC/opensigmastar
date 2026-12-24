#ifndef _G726_H_
#define _G726_H_

struct g726_state;

typedef unsigned char (*g726_encoder_t)(struct g726_state *s, short amp);
typedef short (*g726_decoder_t)(struct g726_state *s, unsigned char code);

typedef struct bitstream_state
{
    unsigned int bitstream;
    int residue;
} bitstream_state_t;

typedef struct g726_state
{
    int rate;
    int bits_per_sample;
    int yl;
    short yu;
    short dms;
    short dml;
    short ap;
    short a[2];
    short b[6];
    short pk[2];
    short dq[6];
    short sr[2];
    int td;
    bitstream_state_t bs;
    g726_encoder_t enc_func;
    g726_decoder_t dec_func;
} g726_state_t;

g726_state_t *g726_init(g726_state_t *s, int bit_rate);
int g726_decode(g726_state_t *s, short *amp, const unsigned char *data, int bytes);
int g726_encode(g726_state_t *s, unsigned char *data, const short *amp, int len);

#endif
