#ifndef _AUDIOAGCPROCESS_H_
#define _AUDIOAGCPROCESS_H_

typedef struct
{
    int max;
    int min;
    int init;
} AgcVolume;

typedef void *AGC_HANDLE;

unsigned int IaaAgc_GetBufferSize(void);
AGC_HANDLE IaaAgc_Init(char *, AgcVolume *, int);
int IaaAgc_Run(AGC_HANDLE, short *, int);
void IaaAgc_Release(AGC_HANDLE);
void IaaAgc_GetLibVersion(unsigned short *, unsigned short *, unsigned short *);
int IaaAgc_GetDGain(AGC_HANDLE);
int IaaAgc_SetTargetPowerIndB(AGC_HANDLE, int);
void IaaAgc_SetNoiseGateEnable(AGC_HANDLE, int);
int IaaAgc_SetNoiseGateIndB(AGC_HANDLE, int);
int IaaAgc_SetDownGainTimeX16(AGC_HANDLE, int);
int IaaAgc_SetUpGainTimeX16(AGC_HANDLE, int);
void IaaAgc_SetInputLenInMs(AGC_HANDLE, int);
void IaaAgc_SetInputPts(AGC_HANDLE, int);
void IaaAgc_SetVolume(AGC_HANDLE, AgcVolume *);
void IaaAgc_SetDropGainmax(AGC_HANDLE, int);

#endif
