#ifndef _AUDIOPROCESS_H_
#define _AUDIOPROCESS_H_

typedef struct
{
    unsigned int point_number;
    unsigned int channel;
    int beamforming_en;
} AudioProcessStruct;

typedef enum
{
    AP_DR_IN_FROM_INSIDE = 0,
    AP_DR_IN_FROM_OUTSIDE = 1,
} AP_DR_IN_MODE;

unsigned int IaaApc_GetBufferSize(void);
int IaaApc_GetPointNum(void);
int IaaApc_Init(char *const, AudioProcessStruct *);
int IaaApc_Run(short *);
void IaaApc_Free(void);
int IaaApc_GetLibVersion(unsigned short *, unsigned short *, unsigned short *);

int IaaApc_SetNrEnable(int);
int IaaApc_SetNrMode(int);
int IaaApc_SetNrSmoothLevel(unsigned int);
int IaaApc_SetNrCostDownLevel(int);
int IaaApc_SetNrConvergeSpeed(int);
int IaaApc_GetSpeechProb(void);

int IaaApc_SetDereverbEnable(int);
int IaaApc_SetDereverbMode(AP_DR_IN_MODE);
int *IaaApc_GetDereverbBuffer(void);
int IaaApc_GetDereverbHalfBufferSize(void);

int IaaApc_SetEqEnable(int, short *);
int IaaApc_BypassRightChannel(int);

void IaaApc_SetVadMode(int);
void IaaApc_SetVadThreshold(int);
int IaaApc_GetVadOut(void);

int IaaApc_AgcRun(short *);
int IaaApc_SetAgcEnable(int);
int IaaApc_SetAgcTargetPowerIndB(int);
void IaaApc_SetAgcNoiseGateEnable(int, int);
int IaaApc_GetAgcGain(void);

#endif
