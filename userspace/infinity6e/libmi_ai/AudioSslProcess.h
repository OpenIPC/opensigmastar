#ifndef _AUDIOSSLPROCESS_H_
#define _AUDIOSSLPROCESS_H_

typedef struct
{
    unsigned int point_number;
    unsigned int sample_rate;
    unsigned int mic_distance;
    unsigned int bf_mode;
} AudioSslInit;

typedef struct
{
    unsigned int temperature;
    int noise_gate_dbfs;
    int direction_frame_num;
} AudioSslConfig;

typedef void *SSL_HANDLE;

#endif
