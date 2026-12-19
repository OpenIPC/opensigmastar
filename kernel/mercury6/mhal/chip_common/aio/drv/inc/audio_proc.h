#ifndef _CHIP_COMMON_AIO_DRV_INC_AUDIO_PROC_H_
#define _CHIP_COMMON_AIO_DRV_INC_AUDIO_PROC_H_


typedef struct
{
    int enable;
    int channels;
    int bit_width;
} AudProcInfoAi_t;

typedef struct
{
    int enable;
    int channels;
    int bit_width;
} AudProcInfoAo_t;

extern AudProcInfoAi_t gAudProInfoAiList[];

extern AudProcInfoAo_t gAudProInfoAoList[];

void AudioProcInit(void);

void AudioProcDeInit(void);

#endif
