#ifndef _CODEC_H_
#define _CODEC_H_

char *get_pw(void);

void ENCODE_simple(char *License, char *code, int EN_OR_DE);

void ENCODE_complex(char *License, char *code, int EN_OR_DE);

int Get_Encode_len(void);

#endif
