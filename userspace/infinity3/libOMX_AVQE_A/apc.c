/* noise reduction, dereverberation, equalizer and gain control: interface */
#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "AudioProcess.h"
#include "apc.h"

#define APC_VERSION_YEAR 0x2017
#define APC_VERSION_DATE 0x0926
#define APC_VERSION_TIME 0x0000

#define SAMPLE_RATE   16000
#define START_SAMPLES 16000
#define EQ_ONE        4096
#define LEVEL_KEEP    0.98f
#define VAD_POWER     -40

#define VAD_BY_LEVEL    1
#define VAD_BY_SPECTRUM 2
#define VAD_BY_NR       3

static struct apc_state *apc;
static float             eq[APC_BINS];
static float             window[APC_BINS];

static int have_state(void)
{
    if (!apc)
        puts("The ApcWorkingBuff is NULL\t");
    return apc != NULL;
}

unsigned int IaaApc_GetBufferSize(void)
{
    unsigned int size = sizeof(struct apc_state) + IaaAgc_GetBufferSize();

    printf("[%s] Working buffer size = %d\n", __func__, size);
    return size;
}

int IaaApc_GetPointNum(void)
{
    return APC_FRAME;
}

int IaaApc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    *year = APC_VERSION_YEAR;
    *date = APC_VERSION_DATE;
    *time = APC_VERSION_TIME;
    return 0;
}

static int start_agc(void)
{
    AgcVolume volume = {0, 0, 0};

    apc->agc = IaaAgc_Init(apc->agc_buffer, &volume, 1);
    if (!apc->agc)
        return -1;
    IaaAgc_SetTargetPowerIndB(apc->agc, -15);
    IaaAgc_SetUpGainTimeX16(apc->agc, 1);
    IaaAgc_SetDownGainTimeX16(apc->agc, 1);
    IaaAgc_SetInputPts(apc->agc, APC_FRAME);
    IaaAgc_SetNoiseGateEnable(apc->agc, 0);
    IaaAgc_SetNoiseGateIndB(apc->agc, -30);
    IaaAgc_SetDropGainmax(apc->agc, 1);
    return 0;
}

int IaaApc_Init(char *const workingBufferAddress, AudioProcessStruct *params)
{
    int i;

    if (!workingBufferAddress || !params)
    {
        puts("The ApcWorkingBuff or AudioProcessStruct is NULL\t");
        return -1;
    }
    if (params->channel < 1 || params->channel > APC_CHANNELS)
        return -1;
    puts("Checking IC....\r");
    if (!audio_check_ic())
    {
        printf("[APC] ****************** Warning!! IC version check wrong, disable APC Lib **********************\n");
        return -1;
    }
    printf("[APC] APC IC check pass. ver.%04x.%04x.%04x\r\n", APC_VERSION_YEAR, APC_VERSION_DATE, APC_VERSION_TIME);

    apc = (struct apc_state *)workingBufferAddress;
    memset(apc, 0, IaaApc_GetBufferSize());
    for (i = 0; i < APC_BINS; i++)
    {
        window[i] = sin(M_PI * i / APC_WINDOW);
        eq[i]     = EQ_ONE;
    }
    apc->dereverb   = &apc->dereverb_state;
    apc->vad        = &apc->vad_state;
    apc->agc_buffer = apc->agc_state;
    algorithm_profile_open();
    apc->points           = APC_FRAME;
    apc->channels         = params->channel;
    apc->beamforming      = params->channel == 1 ? 0 : params->beamforming_en;
    apc->dereverb_enabled = 1;
    apc->nr_enabled       = 1;
    apc->vad_level        = -1;
    apc->vad_spectrum     = -1;
    printf("[APC] Point Number: %d\r\n", APC_FRAME);
    algorithm_profile_number(PROFILE_APC_POINTS, APC_FRAME);
    algorithm_profile_number(PROFILE_APC_BUFFER, IaaApc_GetBufferSize());
    algorithm_profile_text(PROFILE_APC_STATUS, "succeed");

    apc->fft.points = APC_WINDOW;
    puts("Allocate FFT Neon function done.");
    audio_fft_init(&apc->fft);
    puts("\xa2z--------------------------------------------------------------------------------\xa2{");
    puts("\xa2x                                                                                \xa2x");
    puts("\xa2x                                   NEON ENABLE                                  \xa2x");
    puts("\xa2x                                                                                \xa2x");
    puts("\xa2|--------------------------------------------------------------------------------\xa2}");
    for (i = 0; i < APC_CHANNELS; i++)
    {
        apc->nr[i] = &apc->nr_states[i];
        nr_init(apc->nr[i], &apc->nr_work, SAMPLE_RATE);
        nr_set_mode(apc->nr[i], 2);
    }
    apc->eq_ready = 1;
    vad_init(apc->vad);
    if (start_agc())
    {
        printf("[APC] Initialization Error at Line %d\r\n", __LINE__);
        return -1;
    }
    apc->initialized = 1;
    return 0;
}

void IaaApc_Free(void)
{
    if (!have_state())
        return;
    audio_fft_free(&apc->fft);
    algorithm_profile_close();
    if (apc->agc_enabled)
        IaaAgc_Release(apc->agc);
    apc->initialized = 0;
    apc              = NULL;
}

int IaaApc_SetNrEnable(int enable)
{
    if (!have_state())
        return -1;
    apc->nr_enabled = enable;
    algorithm_profile_text(PROFILE_APC_ENABLE, enable == 1 ? "enable" : "disable");
    return 0;
}

int IaaApc_SetNrMode(int mode)
{
    if (!have_state())
        return -1;
    nr_set_mode(apc->nr[0], mode);
    nr_set_mode(apc->nr[1], mode);
    algorithm_profile_number(PROFILE_APC_MODE, mode);
    return 0;
}

int IaaApc_SetNrSmoothLevel(unsigned int level)
{
    if (!have_state())
        return -1;
    if (level > APC_FRAME / 2)
        level = APC_FRAME / 2;
    nr_set_smoothing(apc->nr[0], level * 2);
    nr_set_smoothing(apc->nr[1], level * 2);
    return 0;
}

int IaaApc_SetNrCostDownLevel(int level)
{
    if (!have_state())
        return -1;
    nr_set_cost_down(apc->nr[0], level);
    nr_set_cost_down(apc->nr[1], level);
    return 0;
}

int IaaApc_SetNrConvergeSpeed(int speed)
{
    int interval = speed == 1 ? 2 : speed == 2 ? 1 : 3;

    if (!have_state())
        return -1;
    apc->nr[0]->interval = interval;
    apc->nr[1]->interval = interval;
    return 0;
}

int IaaApc_GetSpeechProb(void)
{
    if (!have_state())
        return -1;
    return (int)apc->nr[0]->prior;
}

int IaaApc_SetDereverbEnable(int enable)
{
    if (!have_state())
        return -1;
    apc->dereverb_enabled = enable;
    if (!enable)
        memset(apc->reverb, 0, sizeof(apc->reverb));
    return 0;
}

int IaaApc_SetDereverbMode(AP_DR_IN_MODE mode)
{
    if (!have_state())
        return -1;
    apc->dereverb_mode = mode;
    return 0;
}

/* the spectra of the near signal and of the difference of its channels */
int *IaaApc_GetDereverbBuffer(void)
{
    if (!have_state())
        return NULL;
    return (int *)apc->near;
}

int IaaApc_GetDereverbHalfBufferSize(void)
{
    return APC_WINDOW;
}

/* table: 257 gains, 256 is 1.0 */
int IaaApc_SetEqEnable(int enable, short *table)
{
    int i;

    if (!have_state())
        return -1;
    apc->eq_enabled = enable;
    if (enable)
        for (i = 0; i < APC_BINS; i++)
            eq[i] = audio_clip(table[i] * 16);
    return 0;
}

int IaaApc_BypassRightChannel(int enable)
{
    if (!have_state())
        return -1;
    apc->bypass_right = enable;
    return 0;
}

void IaaApc_SetVadMode(int mode)
{
    if (have_state())
        apc->vad_mode = mode;
}

/* only forgets the last frames */
void IaaApc_SetVadThreshold(int threshold)
{
    if (have_state())
        vad_restart(apc->vad);
}

int IaaApc_GetVadOut(void)
{
    if (!have_state())
        return -1;
    switch (apc->vad_mode)
    {
    case VAD_BY_LEVEL:
        return apc->vad_level;
    case VAD_BY_SPECTRUM:
        return apc->vad_spectrum;
    case VAD_BY_NR:
        return IaaApc_GetSpeechProb() > 0.5f;
    }
    return -1;
}

/* input of the gain control during the first second */
int IaaApc_AgcRun(short *samples)
{
    if (!have_state())
        return -1;
    if (apc->samples <= START_SAMPLES)
        memcpy(apc->agc_input, samples, apc->points * sizeof(*samples));
    return 0;
}

int IaaApc_SetAgcEnable(int enable)
{
    if (!have_state())
        return -1;
    apc->agc_enabled = enable;
    algorithm_profile_text(PROFILE_AGC_ENABLE, enable == 1 ? "enable" : "disable");
    return 0;
}

int IaaApc_SetAgcTargetPowerIndB(int power)
{
    if (!have_state())
        return -1;
    return IaaAgc_SetTargetPowerIndB(apc->agc, power);
}

void IaaApc_SetAgcNoiseGateEnable(int enable, int power)
{
    if (!have_state())
        return;
    IaaAgc_SetNoiseGateEnable(apc->agc, enable);
    IaaAgc_SetNoiseGateIndB(apc->agc, power);
}

int IaaApc_GetAgcGain(void)
{
    if (!have_state())
        return -1;
    return IaaAgc_GetDGain(apc->agc);
}

static void take_input(const short *samples)
{
    unsigned int channels = apc->channels;
    unsigned int i, k;

    for (k = 0; k < channels; k++)
    {
        memmove(apc->input[k], apc->input[k] + APC_FRAME, APC_FRAME * sizeof(**apc->input));
        for (i = 0; i < APC_FRAME; i++)
            apc->input[k][APC_FRAME + i] = samples[i * channels + k];
    }
}

static void apply_window(float *data)
{
    int i;

    for (i = 0; i < APC_FRAME; i++)
    {
        data[i] *= window[i];
        data[APC_FRAME + i] *= window[APC_FRAME - i];
    }
}

/* returns the channels left */
static int transform_input(void)
{
    int channels = apc->channels;
    int i, k;

    if (apc->beamforming == 1)
    {
        for (i = 0; i < APC_WINDOW; i++)
            apc->data[0][i] = (float)apc->input[0][i] + (float)apc->input[1][i];
        channels = 1;
    }
    else
    {
        for (k = 0; k < channels; k++)
            for (i = 0; i < APC_WINDOW; i++)
                apc->data[k][i] = apc->input[k][i];
    }
    if (apc->bypass_right == 1)
        channels = 1;
    for (k = 0; k < channels; k++)
    {
        apply_window(apc->data[k]);
        audio_fft_forward(&apc->fft, apc->data[k], &apc->peak);
    }
    return channels;
}

static void estimate_reverb(void)
{
    float peak;
    int   i;

    if (!apc->dereverb_enabled || apc->channels != APC_CHANNELS)
        return;
    if (apc->dereverb_mode == AP_DR_IN_FROM_INSIDE)
    {
        for (i = 0; i < APC_WINDOW; i++)
            apc->side[i] = (float)apc->input[0][i] - (float)apc->input[1][i];
        apply_window(apc->side);
        memcpy(apc->near, apc->data[0], sizeof(apc->near));
        audio_fft_forward(&apc->fft, apc->side, &peak);
    }
    dereverb_run(apc->dereverb, apc->level, apc->near, apc->side, apc->reverb);
}

static void equalize(float *data)
{
    const float scale = 1.0f / EQ_ONE;
    int         i;

    data[0] = data[0] * eq[0] * scale;
    data[1] = data[1] * eq[APC_FRAME] * scale;
    for (i = 1; i < APC_FRAME; i++)
    {
        data[2 * i]     = data[2 * i] * eq[i] * scale;
        data[2 * i + 1] = data[2 * i + 1] * eq[i] * scale;
    }
}

static void put_output(short *samples, int channel)
{
    float *data    = apc->data[channel];
    float *overlap = apc->overlap[channel];
    float  peak;
    int    i;

    audio_fft_inverse(&apc->fft, data, &peak);
    apply_window(data);
    for (i = 0; i < APC_FRAME; i++)
        samples[i * apc->channels + channel] = audio_clip((int)(data[i] + overlap[i]));
    memcpy(overlap, data + APC_FRAME, APC_FRAME * sizeof(*overlap));
}

static void run_agc(short *samples)
{
    if (!apc->agc_enabled)
        return;
    IaaAgc_Run(apc->agc, apc->samples <= START_SAMPLES ? apc->agc_input : samples, apc->channels);
    agc_apply(apc->agc, samples, apc->channels);
}

int IaaApc_Run(short *samples)
{
    float peak;
    int   channels, i;

    if (!have_state() || !apc->initialized)
        return -1;
    if (apc->samples <= START_SAMPLES)
        apc->samples += apc->points;
    take_input(samples);
    if (apc->vad_mode == VAD_BY_LEVEL)
    {
        apc->vad_level = vad_run_level(apc->vad, samples, APC_WINDOW, VAD_POWER);
        return 0;
    }

    channels = transform_input();
    estimate_reverb();
    if (apc->vad_mode == VAD_BY_SPECTRUM)
    {
        apc->vad_spectrum = vad_run_spectrum(apc->vad, apc->data[0]);
        audio_fft_inverse(&apc->fft, apc->data[0], &peak);
        return 0;
    }
    for (i = 0; i < channels; i++)
    {
        if (apc->nr_enabled)
            nr_run(apc->nr[i], apc->data[i], apc->reverb);
        if (apc->vad_mode == VAD_BY_NR)
        {
            audio_fft_inverse(&apc->fft, apc->data[0], &peak);
            return 0;
        }
        if (apc->eq_enabled)
            equalize(apc->data[i]);
        if (i == 0 && apc->nr[0]->prior > 0.5f)
            apc->level = (int)audio_fused(apc->peak, (float)apc->level - apc->peak, LEVEL_KEEP);
        put_output(samples, i);
    }
    if (!apc->bypass_right && apc->beamforming == 1)
        for (i = 0; i < APC_FRAME; i++)
            samples[2 * i + 1] = samples[2 * i];
    run_agc(samples);
    return 0;
}
