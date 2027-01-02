#include <math.h>
#include <string.h>

#include "aed_internal.h"

#define SCORE_STEP     0.1f
#define OPERATING_MAX  10
#define LSD_HOLD       20
#define LSD_SILENCE_DB (-80)
#define FFT_WORK_SIZE  16384

enum run_state
{
    STATE_BUSY,
    STATE_DONE,
    STATE_NEVER,
};

_Static_assert(sizeof(struct aed) + FFT_WORK_SIZE <= AED_BUFFER_SIZE, "AED_BUFFER_SIZE is too small");

static struct aed *check_handle(AedHandle handle)
{
    if (!handle)
        ALGO_ERR("[AED] Fail! The handle is null.");
    return handle;
}

unsigned int IaaAed_GetBufferSize(void)
{
    ALGO_MSG("[AED] Working buffer size: %u bytes", AED_BUFFER_SIZE);
    return AED_BUFFER_SIZE;
}

AedHandle IaaAed_Init(char *working_buf_ptr, AedProcessStruct *aed_struct)
{
    struct aed *aed = (struct aed *)working_buf_ptr;

    if (!audio_check_ic())
    {
        ALGO_ERR("[AED] ****************** Fail!! IC version check wrong, disable AED Lib **********************");
        return NULL;
    }
    ALGO_MSG("[AED] IC check pass.");
    if (!aed || !aed_struct || ne10_fft_size_r2c_float32(AED_FFT_POINTS) > FFT_WORK_SIZE)
        return NULL;

    memset(aed, 0, sizeof(*aed));
    aed->config     = *aed_struct;
    aed->fft.tables = ne10_fft_init_r2c_float32(aed + 1, AED_FFT_POINTS);
    aed_enhancer_init(&aed->enhancer);
    aed_detector_init(&aed->detector);
    aed->lsd_hold     = LSD_HOLD;
    aed->run_state    = STATE_NEVER;
    aed->result_state = STATE_NEVER;

    IaaAed_SetSampleRate(aed, AED_SRATE_8K);
    IaaAed_SetSensitivity(aed, AED_SEN_MID);
    IaaAed_SetOperatingPoint(aed, -5);
    IaaAed_SetVadThreshold(aed, -40);
    IaaAed_SetLsdThreshold(aed, -15);
    ALGO_MSG("[AED] FFT mode: floating point mode");
    ALGO_MSG("[AED] Channel: %s", aed->config.channel == 1 ? "Mono" : "Stereo");
    ALGO_MSG("[AED] ANN classify");
    ALGO_MSG("[AED] Internal NR is on");
    ALGO_MSG("[AED] Internal AGC is on");
    aed->initialized = 1;
    return aed;
}

ALGO_AED_RET IaaAed_Config(AedHandle handle)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (!aed->initialized)
    {
        ALGO_ERR("[AED] Fail! Init must called before Config.");
        return ALGO_AED_RET_INVALID_CALLING;
    }
    aed->configured = 1;
    if (aed->config.channel != 1 && aed->config.channel != 2)
    {
        ALGO_ERR("[AED] Fail! Error setting channel");
        return ALGO_AED_RET_INVALID_CHANNEL;
    }
    aed->enhancer.agc.gain = 0;
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_SetSensitivity(AedHandle handle, AedSensitivity sensitivity)
{
    static const struct
    {
        const char *name;
        unsigned    scores;
        unsigned    votes;
    } levels[] = {{"Low", 5, 3}, {"Middle", 5, 2}, {"High", 2, 1}};
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if ((unsigned)sensitivity >= sizeof(levels) / sizeof(levels[0]))
    {
        ALGO_ERR("[AED] Error setting sensitivity");
        return ALGO_AED_RET_INVALID_SENSITIVITY;
    }
    aed->detector.score_count  = levels[sensitivity].scores;
    aed->detector.votes_needed = levels[sensitivity].votes;
    ALGO_MSG("[AED] Sensitivity: %s", levels[sensitivity].name);
    aed_detector_clear_scores(&aed->detector, AED_SCORES);
    return ALGO_AED_RET_SUCCESS;
}

static void close_dump(struct aed *aed)
{
    audio_dump_close(&aed->dump_in);
    audio_dump_close(&aed->dump_out);
}

static void open_dump(struct aed *aed)
{
    char directory[128];

    close_dump(aed);
    if (audio_dump_directory(directory, sizeof(directory)))
        return;
    aed->dump_in  = audio_dump_open(directory, "Audio_SRC_input_data.wav", "wb");
    aed->dump_out = audio_dump_open(directory, "Audio_SRC_output_data.wav", "wb");
    if (aed->dump_in && aed->dump_out)
        return;
    ALGO_ERR("[AED] Fail! The dump files of the sample rate conversion could not be opened");
    close_dump(aed);
}

static void update_dump(struct aed *aed)
{
    int level = audio_dump_level("AUDIO_SRC_DUMP");

    if (level == aed->dump)
        return;
    aed->dump = level;
    if (level == 0)
        close_dump(aed);
    else if (level == 1)
        open_dump(aed);
    else
        ALGO_ERR("[AED] Dump export error");
}

static void write_dump(FILE *file, const short *audio, int count)
{
    if (file)
        fwrite(audio, sizeof(*audio), count, file);
}

ALGO_AED_RET IaaAed_SetSampleRate(AedHandle handle, AedSampleRate srate)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (srate != AED_SRATE_8K && srate != AED_SRATE_16K && srate != AED_SRATE_32K && srate != AED_SRATE_48K)
    {
        ALGO_ERR("[AED] Fail! Error setting sample rate");
        return ALGO_AED_RET_INVALID_SAMPLERATE;
    }
    aed->sample_rate = srate;
    ALGO_MSG("[AED] Input sample rate: %d kHz", (int)srate / 1000);
    if (srate != AED_SRATE_8K)
    {
        aed_resampler_init(&aed->resampler, srate / AED_SRATE_8K);
        aed->dump = audio_dump_level("AUDIO_SRC_DUMP");
        if (aed->dump)
            open_dump(aed);
    }
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_SetOperatingPoint(AedHandle handle, int operating_point)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (operating_point < -OPERATING_MAX)
        operating_point = -OPERATING_MAX;
    if (operating_point > OPERATING_MAX)
        operating_point = OPERATING_MAX;
    aed->detector.threshold = (float)operating_point * SCORE_STEP;
    aed_detector_clear_scores(&aed->detector, AED_SCORES);
    ALGO_MSG("[AED] Operating point: %d", operating_point);
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_SetVadThreshold(AedHandle handle, int threshold_db)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    aed->detector.vad_threshold =
        (int)(exp((double)((float)threshold_db * 0.05f) * 2.302585092994046) * 1024.0 + 0.5);
    ALGO_MSG("[AED] VAD Threshold: %d dB", threshold_db);
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_SetLsdThreshold(AedHandle handle, int threshold_db)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    aed->lsd_threshold = threshold_db;
    ALGO_MSG("[AED] LSD Threshold: %d dB", threshold_db);
    return ALGO_AED_RET_SUCCESS;
}

static void mix_to_mono(int16_t *audio, int count)
{
    int i;

    for (i = 0; i < count; i++)
        audio[i] = (int16_t)(((float)audio[2 * i] + (float)audio[2 * i + 1]) * 0.5f);
}

static ALGO_AED_RET check_run(const struct aed *aed, int expected)
{
    if (!aed->configured)
    {
        ALGO_ERR("[AED] Fail! Config must called before Run.");
        return ALGO_AED_RET_INVALID_CALLING;
    }
    if (aed->result_state == STATE_BUSY)
    {
        ALGO_ERR("[AED] Fail! GetResult is being called");
        return ALGO_AED_RET_API_CONFLICT;
    }
    if (aed->config.point_number != (unsigned int)expected)
    {
        ALGO_ERR("[AED] Fail! Input point number for %d kHz should be %d", aed->sample_rate / 1000, expected);
        return ALGO_AED_RET_INVALID_POINTNUMBER;
    }
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_Run(AedHandle handle, short *audio_io)
{
    struct aed * aed = check_handle(handle);
    ALGO_AED_RET ret;
    int          count;

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (!aed->initialized)
    {
        ALGO_ERR("[AED] Fail! Init error.");
        return ALGO_AED_RET_INIT_ERROR;
    }
    count = AED_HOP * (aed->sample_rate / AED_SRATE_8K);
    ret   = check_run(aed, count);
    if (ret != ALGO_AED_RET_SUCCESS)
        return ret;

    aed->run_state = STATE_BUSY;
    if (aed->config.channel == 2)
        mix_to_mono(audio_io, count);
    if (aed->sample_rate != AED_SRATE_8K)
    {
        update_dump(aed);
        write_dump(aed->dump_in, audio_io, count);
        aed_resampler_run(&aed->resampler, audio_io, aed->resampled, count);
        write_dump(aed->dump_out, aed->resampled, AED_HOP);
        memcpy(audio_io, aed->resampled, AED_HOP * sizeof(*audio_io));
    }
    aed_enhancer_run(&aed->enhancer, &aed->fft, aed->frame, audio_io);
    aed_detector_run(aed, audio_io);
    aed->run_state = STATE_DONE;
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_GetResult(AedHandle handle, int *aed_result)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (aed->run_state == STATE_NEVER)
    {
        ALGO_ERR("[AED] Fail! Run must called before GetResult.");
        return ALGO_AED_RET_INVALID_CALLING;
    }
    if (aed->run_state == STATE_BUSY)
    {
        ALGO_ERR("[AED] Fail! Run is being called");
        return ALGO_AED_RET_API_CONFLICT;
    }
    if (!aed_result)
    {
        ALGO_ERR("[AED] Fail! The result pointer is NULL.");
        return ALGO_AED_RET_INVALID_CALLING;
    }
    aed->result_state = STATE_BUSY;
    *aed_result       = aed->detector.detected;
    aed->result_state = STATE_DONE;
    return ALGO_AED_RET_SUCCESS;
}

static int block_level(const int16_t *audio, unsigned int count)
{
    float32x4_t  sums = vdupq_n_f32(0);
    float        sum;
    unsigned int i;

    if (!count)
        return 0;
    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t v = vcvtq_f32_s32(vmovl_s16(vld1_s16(audio + i)));

        sums = vmlaq_f32(sums, v, v);
    }
    sum = sum_lanes(sums);
    for (; i < count; i++)
        sum += (float)audio[i] * (float)audio[i];
    return (int)sqrt((double)(sum / (float)count));
}

ALGO_AED_RET IaaAed_RunLsd(AedHandle handle, short *audio_input, int *lsd_db)
{
    struct aed *aed = check_handle(handle);
    int         level, db;

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (aed->config.channel == 2)
        mix_to_mono(audio_input, aed->config.point_number);
    level         = block_level(audio_input, aed->config.point_number);
    db            = level ? aed_level_to_db(level) : LSD_SILENCE_DB;
    aed->lsd_loud = db > aed->lsd_threshold;
    *lsd_db       = db;
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_GetLsdResult(AedHandle handle, int *lsd_result)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    if (aed->lsd_loud)
        aed->lsd_hold = 1;
    else if (aed->lsd_hold < LSD_HOLD)
        aed->lsd_hold++;
    else
    {
        *lsd_result = 0;
        return ALGO_AED_RET_SUCCESS;
    }
    *lsd_result = 1;
    return ALGO_AED_RET_SUCCESS;
}

ALGO_AED_RET IaaAed_Release(AedHandle handle)
{
    struct aed *aed = check_handle(handle);

    if (!aed)
        return ALGO_AED_RET_INVALID_HANDLE;
    close_dump(aed);
    aed->initialized = 0;
    return ALGO_AED_RET_SUCCESS;
}
