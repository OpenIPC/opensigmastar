#ifndef __SSL_INTERNAL_H__
#define __SSL_INTERNAL_H__

#include "AudioSslProcess.h"
#include "audio_common.h"

#define SSL_MICS       2
#define SSL_FRAME      128
#define SSL_WINDOW     AUDIO_FFT_POINTS
#define SSL_BINS       (SSL_WINDOW / 2 + 1)
#define SSL_CANDIDATES 9
#define SSL_REJECTED   SSL_CANDIDATES
#define SSL_NO_LAG     (-32768)

struct ssl_object
{
    uint32_t         magic;
    int              initialised;
    AudioSslInit     init;
    AudioSslConfig   config;
    int              max_lag;
    float            energy;
    float            candidate[SSL_CANDIDATES];
    int              votes[SSL_CANDIDATES + 1];
    float            lag_sum[SSL_CANDIDATES];
    float            frame[SSL_MICS][SSL_FRAME];
    float            history[SSL_MICS][SSL_WINDOW];
    float            spectrum[SSL_MICS][2 * SSL_BINS];
    float            work[2 * SSL_BINS];
    float            correlation[SSL_WINDOW];
    struct audio_fft fft;
};

#pragma GCC visibility push(hidden)

void ssl_set_candidates(struct ssl_object *ssl);
void ssl_add_frame(struct ssl_object *ssl, const short *audio);
int  ssl_compare_frames(const struct ssl_object *ssl);
int  ssl_find_lag(struct ssl_object *ssl);
int  ssl_find_direction(struct ssl_object *ssl);

#pragma GCC visibility pop

#endif
