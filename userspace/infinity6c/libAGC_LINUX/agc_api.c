#include <math.h>
#include <string.h>

#include "agc_internal.h"

#ifdef AGC_SHORT_START
#define START_SAMPLES(rate) 0
#else
#define START_SAMPLES(rate) ((unsigned int)(rate) / 2)
#endif

#define AGC_MAGIC        0x30513057
#ifdef CHIP_IFORD
#define AGC_BUFFER_SIZE  0xa8c4
#define AGC_VERSION_YEAR 0x2024
#define AGC_VERSION_DATE 0x0329
#else
#define AGC_BUFFER_SIZE  0xa8b4
#define AGC_VERSION_YEAR 0x2023
#define AGC_VERSION_DATE 0x1107
#endif
#define AGC_VERSION_TIME 0x0000

#define NOISE_POWER 2.5e-06f
#define NOISE_FLOOR 5e-06f
#define HANDLE_MAX  100
#define DB_MIN      -120

enum
{
    AGC_MODE_LEVEL    = 1,
    AGC_MODE_SPECTRUM = 2,
};

_Static_assert(sizeof(struct agc_object) <= AGC_BUFFER_SIZE, "size of the AGC object");

static ALGO_AGC_RET check_init(const AudioAgcInit *init)
{
    if (init->point_number != 128 && init->point_number != 64 && init->point_number != 32)
    {
        ALGO_ERR("[AGC]This AGC Lib only support point_number = %d or %d or %d....", 128, 64, 32);
        return ALGO_AGC_RET_INVALID_POINT_NUMBER;
    }
    if (init->channel < 1 || init->channel > AGC_CHANNELS)
    {
        ALGO_ERR("[AGC]This AGC Lib only support mono or stereo ....");
        return ALGO_AGC_RET_INVALID_CHANNEL;
    }
    switch ((unsigned int)init->sample_rate)
    {
        case IAA_AGC_SAMPLE_RATE_8000:
        case IAA_AGC_SAMPLE_RATE_16000:
        case IAA_AGC_SAMPLE_RATE_32000:
        case IAA_AGC_SAMPLE_RATE_48000:
            return ALGO_AGC_RET_SUCCESS;
        default:
            ALGO_ERR("[AGC]This AGC Lib only support sample rate 8K 16K 32K 48K....");
            return ALGO_AGC_RET_INVALID_SAMPLE_RATE;
    }
}

static int in_range(int value, int min, int max)
{
    return value >= min && value <= max;
}

ALGO_AGC_RET agc_check_curve(const short *input, const short *output, int count)
{
    int i;

    if (!in_range(input[0], DB_MIN, 0) || !in_range(output[0], DB_MIN, 0))
    {
        ALGO_ERR("[AGC] Fail! compression_ratio value error");
        ALGO_ERR("compression_ratio_input[%d] = %d, compression_ratio_output[%d] = %d", 0, input[0], 0, output[0]);
        return ALGO_AGC_RET_INVALID_COMPRESSION_RATIO;
    }
    for (i = 1; i < count; i++)
        if (!in_range(input[i], input[i - 1], 0) || !in_range(output[i], output[i - 1], 0))
        {
            ALGO_ERR("[AGC] Fail! Compression_ratio value error!!!!");
            ALGO_ERR("input[%d] = %d, output[%d] = %d, input[%d] = %d, output[%d] = %d", i, input[i], i, output[i],
                     i - 1, input[i - 1], i - 1, output[i - 1]);
            return ALGO_AGC_RET_INVALID_COMPRESSION_RATIO;
        }
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET agc_check_band_curve(const int *input, const int *output)
{
    int i;

    if (!in_range(input[0], DB_MIN, 0) || !in_range(output[0], DB_MIN, 0))
    {
        ALGO_ERR("[AGC] Frequency domain compression_ratio value error");
        return ALGO_AGC_RET_INVALID_COMPRESSION_RATIO;
    }
    for (i = 1; i < _AGC_CR_NUM; i++)
        if (!in_range(input[i], input[i - 1], 0) || !in_range(output[i], output[i - 1], 0))
        {
            ALGO_ERR("[AGC] Frequency domain compression_ratio value error!!!!");
            ALGO_ERR("Input[%d] = %d, Output[%d] = %d, Input[%d] = %d, Output[%d] = %d", i, input[i], i, output[i],
                     i - 1, input[i - 1], i - 1, output[i - 1]);
            return ALGO_AGC_RET_INVALID_COMPRESSION_RATIO;
        }
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET agc_check_bands(const int *frequency, unsigned int sample_rate)
{
    int max = sample_rate / 2;
    int i;

    if (!in_range(frequency[0], 0, max))
    {
        ALGO_ERR("[AGC] Frequency band value error, frequency_band[0] = %d", frequency[0]);
        return ALGO_AGC_RET_FAILED;
    }
    for (i = 1; i < _AGC_FREQ_BAND_NUM; i++)
        if (!in_range(frequency[i], frequency[i - 1], max))
        {
            ALGO_ERR("[AGC] Frequency band value error, frequency_band[%d] =  %d,frequency_band[%d] = %d", i,
                     frequency[i], i - 1, frequency[i - 1]);
            return ALGO_AGC_RET_FAILED;
        }
    return ALGO_AGC_RET_SUCCESS;
}

static ALGO_AGC_RET check_value(const char *name, int value, int min, int max, ALGO_AGC_RET error)
{
    if (in_range(value, min, max))
        return ALGO_AGC_RET_SUCCESS;
    ALGO_ERR("[AGC] %s value error\t%d", name, value);
    return error;
}

ALGO_AGC_RET agc_check_config(const AudioAgcConfig *config)
{
    const AgcGainInfo *gain = &config->gain_info;
    ALGO_AGC_RET       ret;

    ret = agc_check_curve(config->compression_ratio_input, config->compression_ratio_output, _AGC_CR_NUM);
    if (!ret)
        ret = check_value("DropGainMax", config->drop_gain_max, 0, 120, ALGO_AGC_RET_INVALID_DROP_GAIN_MAX);
    if (!ret)
        ret = check_value("GainStep", config->gain_step, 1, 10, ALGO_AGC_RET_INVALID_GAIN_STEP);
    if (!ret)
        ret = check_value("ReleaseTime", config->release_time, 1, 99, ALGO_AGC_RET_INVALID_RELEASE_TIME);
    if (!ret)
        ret = check_value("AttactTime", config->attack_time, 1, 99, ALGO_AGC_RET_INVALID_ATTACK_TIME);
    if (!ret)
        ret = check_value("noise_gate_attenuation_db", config->noise_gate_attenuation_db, 0, 100,
                          ALGO_AGC_RET_INVALID_NOISE_ATTENU);
    if (!ret)
        ret = check_value("NoiseGateDB", config->noise_gate_db, DB_MIN, 120, ALGO_AGC_RET_INVALID_NOISE_GATE);
    if (!ret)
        ret = check_value("TargetPowerDB", config->drop_gain_threshold, DB_MIN, 0,
                          ALGO_AGC_RET_INVALID_DROP_GAIN_LEVEL);
    if (!ret)
        ret = check_value("dB_info.max", gain->gain_max, DB_MIN, 100, ALGO_AGC_RET_INVALID_GAIN_INFO);
    if (!ret)
        ret = check_value("dB_info.min", gain->gain_min, DB_MIN, 100, ALGO_AGC_RET_INVALID_GAIN_INFO);
    if (!ret)
        ret = check_value("dB_info.init", gain->gain_init, -100, 100, ALGO_AGC_RET_INVALID_GAIN_INFO);
    return ret;
}

static ALGO_AGC_RET check_handle(const struct agc_object *agc, const char *function)
{
    if (!agc)
    {
        ALGO_ERR("[%s]Fail! The agc handle is NULL", function);
        return ALGO_AGC_RET_INVALID_HANDLE;
    }
    if (agc->magic != AGC_MAGIC || !agc->initialized)
    {
        ALGO_ERR("[%s]Fail! Need init before %s", function, function);
        return ALGO_AGC_RET_INVALID_CALLING;
    }
    return ALGO_AGC_RET_SUCCESS;
}

static ALGO_AGC_RET check_pointer(const void *pointer, const char *function)
{
    if (pointer)
        return ALGO_AGC_RET_SUCCESS;
    ALGO_ERR("[%s]Fail! The parameter is NULL", function);
    return ALGO_AGC_RET_FAILED;
}

static int update_dump(struct agc_object *agc)
{
    int  level = audio_dump_level("AUDIO_AGC_DUMP");
    char directory[128];
    char name[64];

    if (level == agc->dump)
        return 0;
    agc->dump = level;
    audio_dump_close(&agc->dump_in);
    audio_dump_close(&agc->dump_out);
    if (level == 0)
        return 0;
    if (level != 1)
    {
        ALGO_ERR("[DebugDumpDataInit]Dump AGC export error");
        return -1;
    }
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    snprintf(name, sizeof(name), "Audio_AGC_input_data_%d.pcm", agc->handle_id);
    agc->dump_in = audio_dump_open(directory, name, "wb");
    snprintf(name, sizeof(name), "Audio_AGC_output_data_%d.pcm", agc->handle_id);
    agc->dump_out = audio_dump_open(directory, name, "wb");
    return 0;
}

static void write_dump(const struct agc_object *agc, FILE *file, const short *audio)
{
    if (file)
        fwrite(audio, sizeof(*audio), agc->init.point_number * agc->init.channel, file);
}

int agc_choose_hop(const AudioAgcInit *init)
{
    int hop = 128;

    if (init->sample_rate == IAA_AGC_SAMPLE_RATE_8000)
        hop = 32;
    else if (init->sample_rate == IAA_AGC_SAMPLE_RATE_16000)
        hop = 64;
    return hop < (int)init->point_number ? hop : (int)init->point_number;
}

unsigned int IaaAgc_GetBufferSize(void)
{
    return AGC_BUFFER_SIZE + 3 * audio_fft_work_size(AGC_WINDOW);
}

AGC_HANDLE IaaAgc_Init(char *working_buffer_address, AudioAgcInit *agc_init)
{
    struct agc_object *agc = (struct agc_object *)working_buffer_address;
    unsigned int       channel;
    int                hop;

    if (!agc || !agc_init)
    {
        ALGO_ERR("[AGC]Fail! The workingBufferAddress or agc_init is NULL");
        return NULL;
    }
    if (!audio_check_ic())
    {
        ALGO_ERR("[AGC]****************** Fail!! IC version check wrong, disable AGC Lib **********************");
        return NULL;
    }
    ALGO_MSG("[AGC]AGC IC check pass. ver.%04x.%04x.%04x", AGC_VERSION_YEAR, AGC_VERSION_DATE, AGC_VERSION_TIME);
    ALGO_MSG("[AGC]FFT mode: floating point mode");
    memset(agc, 0, sizeof(*agc));
    agc->magic = AGC_MAGIC;
    if (check_init(agc_init))
        return NULL;
    agc->init = *agc_init;
    ALGO_MSG("[AGC]Point Number: %d", agc->init.point_number);
    ALGO_MSG("[AGC]Channel: %d", agc->init.channel);
    ALGO_MSG("[AGC]Sample rate: %d", agc->init.sample_rate);
    agc->fft.tables = (ne10_fft_r2c_cfg_float32_t)(agc + 1);
    agc->fft.points = AGC_WINDOW;
    audio_fft_init(&agc->fft);
    hop = agc_choose_hop(agc_init);
    for (channel = 0; channel < agc->init.channel; channel++)
    {
        agc_level_init(&agc->level[channel], hop, agc->init.point_number / hop);
        agc_spectrum_init(&agc->spectrum[channel]);
        audio_fill(agc->noise_power[channel], AGC_BINS, NOISE_POWER);
    }
#ifdef CHIP_IFORD
    if (agc_init->point_number != AGC_FRAME)
    {
        ALGO_ERR("[AGC]Fail! AGC internal initialize error");
        return NULL;
    }
#endif
    if (update_dump(agc))
    {
        ALGO_ERR("[_IaaAgc_Init]Fail! Debug dump init in IaaAgc_Init error");
        return NULL;
    }
    ALGO_MSG("[AGC]AGC internal initialize succeed");
    agc->initialized = 1;
    return agc;
}

AGC_HANDLE IaaAgc_Reset(char *working_buffer_address, AudioAgcInit *agc_init)
{
    return IaaAgc_Init(working_buffer_address, agc_init);
}

ALGO_AGC_RET IaaAgc_Config(AGC_HANDLE handle, AudioAgcConfig *agc_config)
{
    struct agc_object *agc = handle;
    ALGO_AGC_RET       ret = check_handle(agc, __func__);
    unsigned int       channel;

    if (!ret)
        ret = check_pointer(agc_config, __func__);
    if (ret)
        return ret;
    agc->config = *agc_config;
    if (agc_config->user_mode == AGC_MODE_LEVEL || agc_config->user_mode == AGC_MODE_SPECTRUM)
    {
        ret = agc_check_config(agc_config);
        if (ret)
        {
            ALGO_ERR("[AGC]%sConfig Fail!!", agc_config->user_mode == AGC_MODE_SPECTRUM ? "Mode 2 " : "");
            return ret;
        }
    }
    for (channel = 0; channel < agc->init.channel; channel++)
    {
        if (agc_config->user_mode == AGC_MODE_LEVEL)
            agc_level_config(&agc->level[channel], agc_config);
        else if (agc_config->user_mode == AGC_MODE_SPECTRUM)
            agc_spectrum_config(&agc->spectrum[channel], agc_config);
    }
    agc->configured = 1;
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET IaaAgc_GetConfig(AGC_HANDLE handle, AudioAgcInit *agc_init, AudioAgcConfig *agc_config)
{
    const struct agc_object *agc = handle;

    if (!agc)
    {
        ALGO_ERR("[_IaaAgc_GetConfig]Fail! The agc handle is NULL");
        return ALGO_AGC_RET_INVALID_HANDLE;
    }
    if (!agc->configured)
    {
        ALGO_ERR("[_IaaAgc_GetConfig]Fail! Need config before IaaAgc_GetConfig");
        return ALGO_AGC_RET_INVALID_CALLING;
    }
    if (check_pointer(agc_init, __func__) || check_pointer(agc_config, __func__))
        return ALGO_AGC_RET_FAILED;
    *agc_init   = agc->init;
    *agc_config = agc->config;
    return ALGO_AGC_RET_SUCCESS;
}

static ALGO_AGC_RET set_band_curve(struct agc_object *agc, int band, const int *input, const int *output,
                                   const char *function)
{
    ALGO_AGC_RET ret = check_handle(agc, function);
    unsigned int channel;

    if (!ret)
        ret = check_pointer(input, function);
    if (!ret)
        ret = check_pointer(output, function);
    if (ret)
        return ret;
    ret = agc_check_band_curve(input, output);
    if (ret)
    {
        ALGO_ERR("[AGC]Config Fail!!");
        return ret;
    }
    for (channel = 0; channel < agc->init.channel; channel++)
        agc_spectrum_set_curve(&agc->spectrum[channel].band[band], input, output);
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET IaaAgc_SetAgcFreqBand(AGC_HANDLE handle, int *frequency_band)
{
    struct agc_object *agc = handle;
    ALGO_AGC_RET       ret = check_handle(agc, __func__);
    unsigned int       channel;

    if (!ret)
        ret = check_pointer(frequency_band, __func__);
    if (ret)
        return ret;
    ret = agc_check_bands(frequency_band, agc->init.sample_rate);
    if (ret)
    {
        ALGO_ERR("[AGC]Config Fail!!");
        return ret;
    }
    for (channel = 0; channel < agc->init.channel; channel++)
        agc_spectrum_set_bands(&agc->spectrum[channel], frequency_band, agc->init.sample_rate);
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET IaaAgc_SetLowFreqCompressionRatioCurve(AGC_HANDLE handle, int *input, int *output)
{
    return set_band_curve(handle, 0, input, output, __func__);
}

ALGO_AGC_RET IaaAgc_SetMidFreqCompressionRatioCurve(AGC_HANDLE handle, int *input, int *output)
{
    return set_band_curve(handle, 1, input, output, __func__);
}

ALGO_AGC_RET IaaAgc_SetHighFreqCompressionRatioCurve(AGC_HANDLE handle, int *input, int *output)
{
    return set_band_curve(handle, 2, input, output, __func__);
}

ALGO_AGC_RET IaaAgc_SetCompressionRatioCurve(AGC_HANDLE handle, short *input, short *output, int curve_len)
{
    struct agc_object *agc = handle;
    ALGO_AGC_RET       ret = check_handle(agc, __func__);
    unsigned int       channel;
    int                i;

    if (!ret)
        ret = check_pointer(input, __func__);
    if (!ret)
        ret = check_pointer(output, __func__);
    if (ret)
        return ret;
    if (curve_len > AGC_CURVE_MAX)
    {
        ALGO_ERR("[%s]Fail! curve_len %d exceed %d", __func__, curve_len, AGC_CURVE_MAX);
        return ALGO_AGC_RET_INVALID_COMPRESSION_RATIO;
    }
    ret = agc_check_curve(input, output, curve_len);
    if (ret)
        return ret;
    for (channel = 0; channel < agc->init.channel; channel++)
        for (i = 0; i < curve_len; i++)
        {
            agc->level[channel].curve_input[i]  = input[i];
            agc->level[channel].curve_output[i] = output[i];
        }
    ALGO_MSG("[%s]Set compression ratio curve succeed.", __func__);
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET IaaAgc_SetHandleId(AGC_HANDLE handle, int id)
{
    struct agc_object *agc = handle;

    if (!agc)
    {
        ALGO_ERR("[_IaaAgc_SetHandleId]Fail! The agc handle is NULL");
        return ALGO_AGC_RET_INVALID_HANDLE;
    }
    if (id > HANDLE_MAX)
    {
        ALGO_WRN("[_IaaAgc_SetHandleId]Warning! The agc handle id exceed %d", HANDLE_MAX);
        id = HANDLE_MAX;
    }
    if (id < 0)
    {
        ALGO_WRN("[_IaaAgc_SetHandleId]Warning! The agc handle id is negative number");
        id = 0;
    }
    agc->handle_id = id;
    ALGO_MSG("[_IaaAgc_SetHandleId]Set the agc handle id as %d", id);
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET IaaAgc_EnableComfortNoise(AGC_HANDLE handle, int enable, int db)
{
    struct agc_object *agc = handle;
    ALGO_AGC_RET       ret = check_handle(agc, __func__);
    float              power;
    unsigned int       channel;

    if (ret)
        return ret;
    power              = (float)exp(((double)(float)db + 24.21) * 0.2302585092994046);
    agc->comfort_noise = enable;
    for (channel = 0; channel < agc->init.channel; channel++)
        audio_fill(agc->noise_power[channel], AGC_BINS, power);
    ALGO_MSG("[AGC] Comfort noise enable.");
    return ALGO_AGC_RET_SUCCESS;
}

static void add_comfort_noise(struct agc_object *agc, unsigned int channel, short *audio)
{
    unsigned int channels = agc->init.channel;
    unsigned int i;

    memset(agc->work, 0, sizeof(agc->work));
    for (i = 0; i < agc->init.point_number; i++)
        agc->work[i] = audio[i * channels + channel];
    audio_fft_forward(&agc->fft, agc->work);
    audio_add_noise(&agc->noise, agc->work, agc->noise_power[channel], NOISE_FLOOR, 1.0f);
    audio_fft_inverse(&agc->fft, agc->work);
    for (i = 0; i < agc->init.point_number; i++)
        audio[i * channels + channel] = audio_to_sample(agc->work[i]);
}

static void count_samples(struct agc_object *agc)
{
    if (agc->sample_count > START_SAMPLES(agc->init.sample_rate))
        agc->settled = 1;
    else
        agc->sample_count += agc->init.point_number;
}

ALGO_AGC_RET IaaAgc_Run(AGC_HANDLE handle, short *pss_audio_in)
{
    struct agc_object *agc = handle;
    unsigned int       channel;

    if (!agc)
    {
        ALGO_ERR("[_IaaAgc_Run]Fail! The agc handle is NULL");
        return ALGO_AGC_RET_INVALID_HANDLE;
    }
    if (agc->magic != AGC_MAGIC)
    {
        ALGO_ERR("[_IaaAgc_Run]Fail! The agc handle is dirty in IaaAgc_Run");
        return ALGO_AGC_RET_INVALID_HANDLE;
    }
    if (!agc->configured)
    {
        ALGO_ERR("[_IaaAgc_Run]Fail! Need config before IaaAgc_Run");
        return ALGO_AGC_RET_INVALID_CALLING;
    }
    if (check_pointer(pss_audio_in, __func__))
        return ALGO_AGC_RET_FAILED;
    if (update_dump(agc))
    {
        ALGO_ERR("[_IaaAgc_Run]Fail! Debug dump init in IaaAgc_Run error");
        return ALGO_AGC_RET_FAILED;
    }
    write_dump(agc, agc->dump_in, pss_audio_in);
    if (agc->running)
        return ALGO_AGC_RET_API_CONFLICT;
    agc->running = 1;
    if (agc->config.agc_enable && agc->config.user_mode == AGC_MODE_LEVEL)
    {
        count_samples(agc);
        for (channel = 0; channel < agc->init.channel; channel++)
            agc_level_run(agc, channel, pss_audio_in);
    }
    else if (agc->config.agc_enable && agc->config.user_mode == AGC_MODE_SPECTRUM)
    {
        for (channel = 0; channel < agc->init.channel; channel++)
            agc_spectrum_run(agc, channel, pss_audio_in);
    }
    if (agc->comfort_noise)
        for (channel = 0; channel < agc->init.channel; channel++)
            add_comfort_noise(agc, channel, pss_audio_in);
    agc->running = 0;
    write_dump(agc, agc->dump_out, pss_audio_in);
    return ALGO_AGC_RET_SUCCESS;
}

ALGO_AGC_RET IaaAgc_Free(AGC_HANDLE handle)
{
    struct agc_object *agc = handle;
    ALGO_AGC_RET       ret = check_handle(agc, __func__);

    if (ret)
        return ret;
    if (agc->running)
        return ALGO_AGC_RET_API_CONFLICT;
    audio_dump_close(&agc->dump_in);
    audio_dump_close(&agc->dump_out);
    agc->initialized = 0;
    return ALGO_AGC_RET_SUCCESS;
}
