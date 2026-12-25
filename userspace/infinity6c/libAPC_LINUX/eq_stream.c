#include <math.h>
#include <string.h>

#include "eq_internal.h"

#define NOISE_POWER 2.5e-06f
#define NOISE_FLOOR 5e-06f

static void apply_window(float *samples)
{
    int i;

    for (i = 0; i < EQ_POINTS; i++)
    {
        samples[i]             = samples[i] * audio_window[i];
        samples[EQ_POINTS + i] = samples[EQ_POINTS + i] * audio_window[EQ_POINTS - i];
    }
}

void eq_load_frame(short *frame, const short *audio, unsigned int channel, unsigned int channels)
{
    int i;

    memcpy(frame, frame + EQ_POINTS, EQ_POINTS * sizeof(*frame));
    for (i = 0; i < EQ_POINTS; i++)
        frame[EQ_POINTS + i] = audio[i * channels + channel];
}

void eq_analyse(struct audio_fft *fft, const short *frame, float *work)
{
    int i;

    for (i = 0; i < 2 * EQ_POINTS; i++)
        work[i] = frame[i];
    apply_window(work);
    audio_fft_forward(fft, work);
}

void eq_synthesize(struct audio_fft *fft, float *work, float *overlap, short *audio, unsigned int channels)
{
    int i;

    audio_fft_inverse(fft, work);
    apply_window(work);
    for (i = 0; i < EQ_POINTS; i++)
        audio[i * channels] = audio_to_sample(work[i] + overlap[i]);
    memcpy(overlap, work + EQ_POINTS, EQ_POINTS * sizeof(*overlap));
}

static void set_noise_power(struct eq_noise *noise, float power)
{
    int channel;

    for (channel = 0; channel < EQ_CHANNELS; channel++)
        audio_fill(noise->power[channel], _EQ_BAND_NUM, power);
}

void eq_noise_init(struct eq_noise *noise)
{
    set_noise_power(noise, NOISE_POWER);
}

void eq_noise_enable(struct eq_noise *noise, int enable, int db)
{
    noise->enable = enable;
    set_noise_power(noise, (float)exp(((double)(float)db + 24.21) * 0.2302585092994046));
}

void eq_noise_run(struct eq_noise *noise, struct audio_fft *fft, float *work, short *audio, unsigned int channels)
{
    unsigned int channel;
    int          i;

    for (channel = 0; channel < channels; channel++)
    {
        memset(work, 0, 2 * _EQ_BAND_NUM * sizeof(*work));
        for (i = 0; i < EQ_POINTS; i++)
            work[i] = audio[i * channels + channel];
        audio_fft_forward(fft, work);
        audio_add_noise(&noise->state, work, noise->power[channel], NOISE_FLOOR, 1.0f);
        audio_fft_inverse(fft, work);
        for (i = 0; i < EQ_POINTS; i++)
            audio[i * channels + channel] = audio_to_sample(work[i]);
    }
}

static FILE *open_dump(const char *directory, const char *library, const char *kind, int id)
{
    char name[64];

    snprintf(name, sizeof(name), "Audio_%s_%s_data_%d.pcm", library, kind, id);
    return audio_dump_open(directory, name, "wb");
}

int eq_dump_update(struct eq_dump *dump, int level, const struct eq_dump_name *name, int id)
{
    char directory[128];

    if (level == dump->level)
        return 0;
    eq_dump_close(dump);
    dump->level = level;
    if (level == 0)
        return 0;
    if (level != 1)
    {
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump %s export error.", name->label);
        return -1;
    }
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    if (name->has_input)
        dump->in = open_dump(directory, name->file, "input", id);
    dump->out = open_dump(directory, name->file, "output", id);
    return 0;
}

void eq_dump_write(FILE *file, const short *audio, unsigned int channels)
{
    if (file)
        fwrite(audio, sizeof(*audio), EQ_POINTS * channels, file);
}

void eq_dump_close(struct eq_dump *dump)
{
    audio_dump_close(&dump->in);
    audio_dump_close(&dump->out);
    dump->level = 0;
}
