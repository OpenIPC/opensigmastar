#include <math.h>
#include <stdlib.h>
#include <string.h>

#define IaaAed_RunLsd IaaAed_RunLsd_infinity6c
#include "aed_internal.h"
#undef IaaAed_RunLsd
#ifdef AED_API_2019
#include "AudioProcess.h"
#endif
#include "AudioSRCProcess.h"
#include "mi_aed.h"

#ifndef AED_VERSION_YEAR
#define AED_VERSION_YEAR 0x2021
#define AED_VERSION_DATE 0x0625
#endif

#define SCORE_STEP        10.0f
#define OPERATING_MAX     10
#define OPERATING_DEFAULT (-5)
#define VAD_DEFAULT_DB    (-40)
#define LSD_DEFAULT_DB    (-15)
#define LSD_HOLD          20
#define LSD_SILENCE_DB    (-80)
#define LSD_START_CALLS   62
#define LSD_LAST_CALL     5599
#define LSD_RESTART_CALL  64
#define QUIET_FRAMES      94
#define FRAME_SHIFT       5

struct mi_aed
{
    struct aed core;
    SRC_HANDLE src;
    int        quiet_frames;
#ifdef AED_API_2019
    APC_HANDLE   apc;
    unsigned int lsd_calls;
    float        lsd_energy;
#endif
};

static const struct
{
    const char * name;
    unsigned int scores;
    unsigned int votes;
} sensitivities[] = {{"Low", 5, 3}, {"Middle", 5, 2}, {"High", 2, 1}};

#ifdef AED_API_2019
static int start_enhancer(struct mi_aed *aed, char *buffer, AudioApcBufferConfig *enable)
{
    AudioProcessInit init = {AED_HOP, 1, IAA_APC_SAMPLE_RATE_8000};
    AudioAnrConfig   anr  = {1, 2, 20, 10, NR_SPEED_MID};
    AudioEqConfig    eq   = {0};
    AudioHpfConfig   hpf  = {0, 0, AUDIO_HPF_FREQ_150};
    AudioAgcConfig   agc  = {
        .agc_enable               = 1,
        .user_mode                = 1,
        .gain_info                = {20, 0, 0},
        .drop_gain_max            = 60,
        .attack_time              = 1,
        .release_time             = 1,
        .compression_ratio_input  = {-70, -60, -30, 0, 0},
        .compression_ratio_output = {-70, -45, -18, 0, 0},
        .target_level_db          = -20,
        .noise_gate_db            = -40,
    };

    aed->apc = IaaApc_Init(buffer, &init, enable);
    return IaaApc_Config(aed->apc, &anr, &eq, &hpf, NULL, NULL, &agc);
}
#endif

#ifdef SIGMASTAR_BUGS
static struct
{
    float pre_emphasis;
    float previous_energy;
    float lsd_energy;
    int   frames;
    int   recording;
    int   busy;
    int   loud_frames;
    int   pending;
    int   pending_frames;
    int   quiet_frames;
} shared;

static void load_shared(struct mi_aed *aed)
{
    struct aed_detector *detector = &aed->core.detector;

    detector->pre_emphasis    = shared.pre_emphasis;
    detector->previous_energy = shared.previous_energy;
    detector->frames          = shared.frames;
    detector->recording       = shared.recording;
    detector->busy            = shared.busy;
    detector->loud_frames     = shared.loud_frames;
    detector->pending         = shared.pending;
    detector->pending_frames  = shared.pending_frames;
    aed->quiet_frames         = shared.quiet_frames;
}

static void save_shared(const struct mi_aed *aed)
{
    const struct aed_detector *detector = &aed->core.detector;

    shared.pre_emphasis    = detector->pre_emphasis;
    shared.previous_energy = detector->previous_energy;
    shared.frames          = detector->frames;
    shared.recording       = detector->recording;
    shared.busy            = detector->busy;
    shared.loud_frames     = detector->loud_frames;
    shared.pending         = detector->pending;
    shared.pending_frames  = detector->pending_frames;
    shared.quiet_frames    = aed->quiet_frames;
}
#endif

static void print_sample_rate(unsigned int rate)
{
    printf("[AED] Input sample rate: %u kHz\n", rate / 1000);
}

static struct mi_aed *start(unsigned int points, unsigned int channel)
{
    unsigned int   size = (sizeof(struct mi_aed) + ne10_fft_size_r2c_float32(AED_FFT_POINTS) + 15) & ~15u;
    struct mi_aed *aed;
#ifdef AED_API_2019
    AudioApcBufferConfig enable    = {.anr_enable = 1, .agc_enable = 1};
    unsigned int         apc_start = size;

    size += IaaApc_GetBufferSize(&enable);
#endif
    aed = malloc(size);

    printf("[AED] Working buffer size: %u bytes\n", size);
    if (!aed)
    {
        puts("Error of malloc working buffer failed ");
        return NULL;
    }
    if (!audio_check_ic())
    {
        puts("[AED] ****************** Warning!! IC version check wrong, disable AED Lib **********************\r");
        goto failed;
    }
    printf("[AED] IC check pass. ver.%04x.%04x.%04x\r\n", AED_VERSION_YEAR, AED_VERSION_DATE, 0);
    memset(aed, 0, sizeof(*aed));
    aed->core.config.point_number = points;
    aed->core.config.channel      = channel;
    aed->core.fft.tables          = ne10_fft_init_r2c_float32(aed + 1, AED_FFT_POINTS);
    aed->core.lsd_hold            = LSD_HOLD;
    aed_detector_init(&aed->core.detector);
#ifdef AED_API_2019
    if (start_enhancer(aed, (char *)aed + apc_start, &enable))
    {
        puts("[AED] APC Config ERROR");
        goto failed;
    }
#else
    aed_enhancer_init(&aed->core.enhancer);
#endif
    print_sample_rate(AED_SRATE_8K);
    MI_AED_SetSensitivity(aed, AED_SEN_MID);
    MI_AED_SetOperatingPoint(aed, OPERATING_DEFAULT);
    MI_AED_SetVadThreshold(aed, VAD_DEFAULT_DB);
    MI_AED_SetLsdThreshold(aed, LSD_DEFAULT_DB);
    puts("[AED] FFT mode: floating point mode");
    printf("[AED] Channel: %s\n", channel == 1 ? "Mono" : "Stereo");
    puts("[AED] ANN classify");
    puts("[AED] Internal NR is on");
    puts("[AED] Internal AGC is on");
    aed->core.initialized = 1;
    return aed;

failed:
    free(aed);
    puts("Error of init handle failed ");
    return NULL;
}

static int start_resampler(struct mi_aed *aed, unsigned int rate)
{
    SRCStructProcess config = {.channel = 1, .point_number = aed->core.config.point_number};
    char *           buffer;

    config.WaveIn_srate = rate / 1000;
    config.mode         = rate == AED_SRATE_16K ? SRC_16k_to_8k : rate == AED_SRATE_32K ? SRC_32k_to_8k : SRC_48k_to_8k;
    buffer              = malloc(IaaSrc_GetBufferSize(config.mode));
    if (!buffer)
        return -1;
    aed->src = IaaSrc_Init(buffer, &config);
    if (aed->src)
        return 0;
    free(buffer);
    return -1;
}

static void stop(struct mi_aed *aed)
{
    free(aed->src);
    free(aed);
}

MI_AED_HANDLE MI_AED_Init(AedParams *aed_params, int *point_number)
{
    unsigned int   rate = aed_params->sample_rate;
    unsigned int   points;
    struct mi_aed *aed;

    if (rate != AED_SRATE_8K && rate != AED_SRATE_16K && rate != AED_SRATE_32K && rate != AED_SRATE_48K)
    {
        fwrite("Unsupported sample rate\n", 1, 24, stderr);
#ifdef SIGMASTAR_BUGS
        exit(1);
#endif
        return NULL;
    }
    points        = AED_HOP * (rate / AED_SRATE_8K);
    *point_number = points * aed_params->channel;
    aed           = start(points, aed_params->channel);
    if (!aed)
        return NULL;
    aed->core.sample_rate = rate;
    print_sample_rate(rate);
    if (rate != AED_SRATE_8K && start_resampler(aed, rate))
    {
        fwrite("Error initializing SRC\n", 1, 23, stderr);
#ifdef SIGMASTAR_BUGS
        exit(1);
#endif
        stop(aed);
        return NULL;
    }
    return aed;
}

MI_AED_RET MI_AED_Uninit(MI_AED_HANDLE handle)
{
    if (!handle)
        return MI_AED_RET_INVALID_HANDLE;
#ifdef SIGMASTAR_BUGS
    free(handle);
#else
    stop(handle);
#endif
    return MI_AED_RET_SUCCESS;
}

MI_AED_RET MI_AED_SetSensitivity(MI_AED_HANDLE handle, AedSensitivity sensitivity)
{
    struct mi_aed *aed = handle;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    if ((unsigned int)sensitivity < sizeof(sensitivities) / sizeof(sensitivities[0]))
    {
        aed->core.detector.score_count  = sensitivities[sensitivity].scores;
        aed->core.detector.votes_needed = sensitivities[sensitivity].votes;
        printf("[AED] Sensitivity: %s\n", sensitivities[sensitivity].name);
    }
    else
        puts("[AED] Error setting sensitivity");
    aed_detector_clear_scores(&aed->core.detector, AED_SCORES);
    return MI_AED_RET_SUCCESS;
}

MI_AED_RET MI_AED_SetOperatingPoint(MI_AED_HANDLE handle, int operating_point)
{
    struct mi_aed *aed = handle;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    if (operating_point < -OPERATING_MAX)
        operating_point = -OPERATING_MAX;
    if (operating_point > OPERATING_MAX)
        operating_point = OPERATING_MAX;
    aed->core.detector.threshold = (float)operating_point / SCORE_STEP;
    aed_detector_clear_scores(&aed->core.detector, AED_SCORES);
    printf("[AED] Operating point: %d\n", operating_point);
    return MI_AED_RET_SUCCESS;
}

static int db_to_amplitude(int db)
{
    return (int)(pow(10.0, (double)((float)db / 20.0f)) * 32768.0 / (1 << FRAME_SHIFT) + 0.5);
}

MI_AED_RET MI_AED_SetVadThreshold(MI_AED_HANDLE handle, int threshold_db)
{
    struct mi_aed *aed = handle;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    aed->core.detector.vad_threshold = db_to_amplitude(threshold_db);
    printf("[AED] VAD Threshold: %d dB\n", threshold_db);
    return MI_AED_RET_SUCCESS;
}

MI_AED_RET MI_AED_SetLsdThreshold(MI_AED_HANDLE handle, int threshold_db)
{
    struct mi_aed *aed = handle;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    aed->core.lsd_threshold = threshold_db;
    printf("[AED] LSD Threshold: %d dB\n", threshold_db);
    return MI_AED_RET_SUCCESS;
}

static void mix_to_mono(int16_t *audio, int count)
{
    int i;

    for (i = 0; i < count; i++)
        audio[i] = (int16_t)(((float)audio[2 * i] + (float)audio[2 * i + 1]) * 0.5f);
}

static void count_quiet_frames(struct mi_aed *aed, float previous_energy)
{
    const struct aed_detector *detector = &aed->core.detector;
    float energy = (float)sqrt((double)((detector->previous_energy + previous_energy) * (1.0f / AED_FFT_POINTS)));

    if ((float)detector->vad_threshold < energy)
        aed->quiet_frames = 0;
    else if (++aed->quiet_frames == QUIET_FRAMES)
    {
        printf("The volume has been too low for %d seconds.\n", AED_HOP * QUIET_FRAMES / AED_SRATE_8K);
        aed->quiet_frames = 0;
    }
}

MI_AED_RET MI_AED_Run(MI_AED_HANDLE handle, short *audio_input)
{
    struct mi_aed *aed = handle;
    float          energy;
    int            count;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    count = aed->core.config.point_number;
    if (aed->core.config.channel == 2)
        mix_to_mono(audio_input, count);
    if (aed->core.sample_rate != AED_SRATE_8K)
    {
        IaaSrc_Run(aed->src, audio_input, aed->core.resampled, count);
        memcpy(audio_input, aed->core.resampled, sizeof(aed->core.resampled));
    }
#ifdef AED_API_2019
    IaaApc_Run(aed->apc, audio_input);
#else
    aed_enhancer_run(&aed->core.enhancer, &aed->core.fft, aed->core.frame, audio_input);
#endif
#ifdef SIGMASTAR_BUGS
    load_shared(aed);
#endif
    energy = aed->core.detector.previous_energy;
    aed_detector_run(&aed->core, audio_input);
    count_quiet_frames(aed, energy);
#ifdef SIGMASTAR_BUGS
    save_shared(aed);
#endif
    return MI_AED_RET_SUCCESS;
}

MI_AED_RET MI_AED_GetResult(MI_AED_HANDLE handle)
{
    struct mi_aed *aed = handle;

    return aed ? aed->core.detector.detected : MI_AED_RET_INVALID_HANDLE;
}

#ifdef AED_API_2019
MI_AED_RET MI_AED_RunLsd(MI_AED_HANDLE handle, short *audio_input, int agc_gain)
{
    struct mi_aed *aed = handle;
    int            shift, limit;
    unsigned int   block;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    aed->core.lsd_loud = 0;
    if (++aed->lsd_calls <= LSD_START_CALLS)
        return MI_AED_RET_SUCCESS;
    if (aed->lsd_calls > LSD_LAST_CALL)
        aed->lsd_calls = LSD_RESTART_CALL;
#ifdef SIGMASTAR_BUGS
    aed->lsd_energy = shared.lsd_energy;
#endif
    limit = db_to_amplitude(aed->core.lsd_threshold + agc_gain);
    shift = FRAME_SHIFT;
    for (block = 0; block < aed->core.config.point_number / AED_HOP; block++)
    {
        float scale, level, sum = 0;
        int   i;

        if (aed->core.config.channel == 2)
            shift++;
        scale = 1.0f / (float)(1 << shift);
        for (i = 0; i < AED_HOP; i++)
        {
            float value = aed->core.config.channel == 2 ? (float)audio_input[2 * i] + (float)audio_input[2 * i + 1]
                                                         : (float)audio_input[i];

            value *= scale;
            sum += value * value;
        }
        level           = sqrtf((sum + aed->lsd_energy) * (1.0f / AED_FFT_POINTS));
        aed->lsd_energy = sum;
        if (level > (float)limit)
            aed->core.lsd_loud = 1;
    }
#ifdef SIGMASTAR_BUGS
    shared.lsd_energy = aed->lsd_energy;
#endif
    return MI_AED_RET_SUCCESS;
}

MI_AED_RET MI_AED_GetLsdResult(MI_AED_HANDLE handle)
{
    struct mi_aed *aed = handle;

    return aed ? aed->core.lsd_loud : MI_AED_RET_INVALID_HANDLE;
}
#else
static int level_to_db(int level)
{
    int i;

    if (level < 1)
        return LSD_SILENCE_DB;
    for (i = 0; i < AED_LEVELS - 1; i++)
        if (aed_level[i] <= level)
            break;
    return -i;
}

int IaaAed_RunLsd(MI_AED_HANDLE handle, short *audio_input)
{
    struct mi_aed *aed   = handle;
    int            count = aed->core.config.point_number;
    float          sum   = 0;
    int            i, db;

    if (aed->core.config.channel == 2)
        mix_to_mono(audio_input, count);
    for (i = 0; i < count; i++)
        sum += (float)audio_input[i] * (float)audio_input[i];
    db                 = level_to_db((int)sqrtf(sum / (float)count));
    aed->core.lsd_loud = db > aed->core.lsd_threshold;
    return db;
}

MI_AED_RET MI_AED_RunLsd(MI_AED_HANDLE handle, short *audio_input, int agc_gain)
{
    (void)agc_gain;
    return handle ? IaaAed_RunLsd(handle, audio_input) : MI_AED_RET_INVALID_HANDLE;
}

MI_AED_RET MI_AED_GetLsdResult(MI_AED_HANDLE handle)
{
    struct mi_aed *aed = handle;

    if (!aed)
        return MI_AED_RET_INVALID_HANDLE;
    if (aed->core.lsd_loud)
        aed->core.lsd_hold = 1;
    else if (aed->core.lsd_hold < LSD_HOLD)
        aed->core.lsd_hold++;
    else
        return 0;
    return 1;
}
#endif
