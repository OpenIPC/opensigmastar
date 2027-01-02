#ifndef _AUDIOSRCPROCESS_H_
#define _AUDIOSRCPROCESS_H_

typedef enum
{
    SRC_8k_to_16k = 0,
    SRC_8k_to_32k = 1,
    SRC_8k_to_48k = 2,
    SRC_16k_to_8k = 3,
    SRC_16k_to_32k = 4,
    SRC_16k_to_48k = 5,
    SRC_32k_to_8k = 6,
    SRC_32k_to_16k = 7,
    SRC_32k_to_48k = 8,
    SRC_48k_to_8k = 9,
    SRC_48k_to_16k = 10,
    SRC_48k_to_32k = 11,
} SrcConversionMode;

typedef enum
{
    SRATE_8K = 8,
    SRATE_16K = 16,
    SRATE_32K = 32,
    SRATE_48K = 48,
} SrcInSrate;

typedef void *SRC_HANDLE;

typedef struct
{
    SrcInSrate WaveIn_srate;
    SrcConversionMode mode;
    unsigned int channel;
    unsigned int point_number;
} SRCStructProcess;

unsigned int IaaSrc_GetBufferSize(SrcConversionMode);
SRC_HANDLE IaaSrc_Init(char *, SRCStructProcess *);
int IaaSrc_Run(SRC_HANDLE, short *, short *, int);
int IaaSrc_Release(SRC_HANDLE);

#endif
