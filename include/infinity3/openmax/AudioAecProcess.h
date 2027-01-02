#ifndef _AUDIOAECPROCESS_H_
#define _AUDIOAECPROCESS_H_

typedef struct
{
    unsigned int point_number;
    unsigned int nearend_channel;
    unsigned int farend_channel;
} AudioAecProcessStruct;

unsigned int IaaAec_GetBufferSize(void);
int IaaAec_Init(char *, AudioAecProcessStruct *);
int IaaAec_Reset(char *, AudioAecProcessStruct *);
int IaaAec_Free(void);
int IaaAec_Run(short *, short *);
int IaaAec_SetGenDRInputBufEn(int);
int IaaAec_SetDRInputBufAddress(int *, int);
int IaaAec_GetLibVersion(unsigned short *, unsigned short *, unsigned short *);
int IaaAec_SetMode(int);

#endif
