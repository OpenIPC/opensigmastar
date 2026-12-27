#ifndef __EQ_INTERNAL_H__
#define __EQ_INTERNAL_H__

#include "AudioEqProcess.h"
#include "audio_common.h"
#include "audio_debug.h"

#define EQ_POINTS         128
#define EQ_CHANNELS       2
#define EQ_FILTERS        10
#define EQ_RATES          4
#define EQ_CUTOFFS        4
#define EQ_CUTOFF_500     3
#define EQ_HIGH_PASS_BINS 17
#define EQ_HIGH_PASS_UNIT 256
#define EQ_FIR_80_TAPS    257
#define EQ_FIR_500_TAPS   129
#define EQ_RESPONSE       512

enum
{
    EQ_HIGH_PASS_SPECTRUM = 1,
    EQ_HIGH_PASS_FIR      = 2,
};

struct eq_filter
{
    int   enable;
    int   direct;
    float b[3];
    float a[3];
    float input[2];
    float output[2];
};

struct eq_state
{
    float            gain[_EQ_BAND_NUM];
    float            high_pass[_EQ_BAND_NUM];
    int              sample_rate;
    struct eq_filter filter[EQ_FILTERS];
};

struct eq_line
{
    int16_t samples[EQ_FIR_80_TAPS + EQ_POINTS];
};

struct eq_noise
{
    int                enable;
    float              power[EQ_CHANNELS][_EQ_BAND_NUM];
    struct audio_noise state;
};

struct eq_design
{
    int               id;
    AudioFilterConfig config;
};

struct eq_object
{
    unsigned int       magic;
    AudioEqInit        init;
    AudioEqConfig      config;
    AudioHpfConfig     high_pass_config;
    int                initialized;
    int                configured;
    int                running;
    int                handle_id;
    int                dump;
    FILE *             dump_in;
    FILE *             dump_out;
    int                designed;
    int                filter_dump;
    FILE *             filter_in;
    FILE *             filter_out;
    struct audio_debug debug;
    struct eq_noise    noise;
    struct eq_state    eq[EQ_CHANNELS];
    struct eq_line     line[EQ_CHANNELS];
    short              frame[EQ_CHANNELS][2 * EQ_POINTS];
    float              overlap[EQ_CHANNELS][EQ_POINTS];
    float              work[2 * _EQ_BAND_NUM];
    struct audio_fft   fft;
};

#pragma GCC visibility push(hidden)

extern const int16_t eq_high_pass_bins[EQ_RATES][EQ_CUTOFFS][EQ_HIGH_PASS_BINS];
extern const float   eq_fir_80[EQ_FIR_80_TAPS];
extern const float   eq_fir_500[EQ_FIR_500_TAPS];

int eq_find_high_pass(int sample_rate, int cutoff, int16_t *table);

void        eq_init(struct eq_state *eq, int sample_rate);
ALGO_EQ_RET eq_configure(struct eq_state *eq, const AudioEqConfig *config);
ALGO_EQ_RET eq_configure_high_pass(struct eq_state *eq, int cutoff);
void        eq_design(struct eq_state *eq, int number, const AudioFilterConfig *config);
int         eq_check_filter(const struct eq_state *eq, const AudioFilterConfig *config);
void        eq_apply_filters(struct eq_state *eq, unsigned int channels, short *audio);
void        eq_response(const struct eq_state *eq, float *response);
void        eq_apply_gain(const struct eq_state *eq, float *bins);
void        eq_apply_high_pass(const struct eq_state *eq, int cutoff, float *bins);
int         eq_run_high_pass(struct eq_line *line, int cutoff, int16_t *samples);

int eq_read_designs(struct eq_design *designs, int *number, char *buffer, const char *path, unsigned int size);

void eq_load_frame(short *frame, const short *audio, unsigned int channel, unsigned int channels);
void eq_analyse(struct audio_fft *fft, const short *frame, float *work);
void eq_synthesize(struct audio_fft *fft, float *work, float *overlap, short *audio, unsigned int channels);

void eq_noise_init(struct eq_noise *noise);
void eq_noise_enable(struct eq_noise *noise, int enable, int db);
void eq_noise_run(struct eq_noise *noise, struct audio_fft *fft, float *work, short *audio, unsigned int channels);

#pragma GCC visibility pop

#endif
