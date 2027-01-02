#ifndef _AUDIOWNRPROCESS_H_
#define _AUDIOWNRPROCESS_H_

typedef struct
{
    unsigned int point_number;
    unsigned int channel;
    unsigned int beamforming_en;
    unsigned int fs;
    unsigned int fc;
    unsigned int nf_degree;
} WnrParams;

unsigned int IaaWnr_GetBufferSize(void);
int IaaWnr_Init(char *, WnrParams *);
int IaaWnr_Run(short *);
void IaaWnr_SetWnrEnable(int);
void IaaWnr_SetHpfEnable(int);
void IaaWnr_SetNoiseFilterEnable(int);
int IaaWnr_SetEqEnable(int, short *);
void IaaWnr_SetBypassRightChannelEnable(int);
int IaaWnr_Release(void);

#endif
