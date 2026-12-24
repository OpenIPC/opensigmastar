#ifndef _G711_H_
#define _G711_H_

#define G711_ALAW 0
#define G711_ULAW 1

extern unsigned char _u2a[128];
extern unsigned char _a2u[128];

void G711Encoder(const short *pcm, unsigned char *code, int size, int law);
void G711Decoder(short *pcm, const unsigned char *code, int size, int law);
void G711Covert(unsigned char *dst, const unsigned char *src, int size, int law);

#endif
