#ifndef _CODEC_H
#define _CODEC_H

#ifdef __cplusplus
extern "C" {
#endif

char *get_pw(void);
void ENCODE_simple(char *plain, char *code, int EN_OR_DE);
void ENCODE_complex(char *plain, char *code, int EN_OR_DE);
int Get_Encode_len(void);

#ifdef __cplusplus
}
#endif

#endif
