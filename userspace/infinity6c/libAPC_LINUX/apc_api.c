#include <string.h>

#include "apc_internal.h"

#define APC_VERSION_MAJOR 2
#ifdef CHIP_IFORD
#define APC_VERSION_MINOR 5
#define APC_VERSION       "2024.0529.0000"
#define APC_JSON_ERROR    ALGO_APC_RET_FAILED
#define APC_OBJECT_SIZE   34124
#define APC_ANR_SIZE      340912
#define APC_EQ_SIZE       4048
#define APC_AGC_SIZE      31624
#else
#define APC_VERSION_MINOR 3
#define APC_VERSION       "2023.1107.0000"
#define APC_JSON_ERROR    ALGO_APC_RET_INVALID_HANDLE
#define APC_OBJECT_SIZE   34104
#define APC_ANR_SIZE      333624
#define APC_EQ_SIZE       3840
#define APC_AGC_SIZE      31608
#endif
#define APC_NOISE_SIZE    1064
#define HANDLE_MAX        100
#define GAIN_UNSET        -150.0f

_Static_assert(sizeof(struct apc_object) <= APC_OBJECT_SIZE, "size of the APC object");
_Static_assert(sizeof(struct apc_anr) <= APC_ANR_SIZE, "size of the noise reduction");
_Static_assert(APC_CHANNELS * sizeof(struct eq_state) <= APC_EQ_SIZE, "size of the equalizer");
_Static_assert(sizeof(struct agc_object) <= APC_AGC_SIZE, "size of the gain control");

int apc_is_null(const struct apc_object *apc, const char *function)
{
    if (!apc)
        ALGO_ERR("[_%s]Fail! The apc handle is NULL.", function);
    return !apc;
}

int apc_not_ready(const struct apc_object *apc, int ready, const char *state, const char *function)
{
    if (apc->magic == APC_MAGIC && ready)
        return 0;
    ALGO_ERR("[_%s]Fail! Need %s before %s.", function, state, function);
    return 1;
}

int apc_no_pointer(const void *pointer, const char *function)
{
    if (!pointer)
        ALGO_ERR("[_%s]Fail! The parameter is NULL.", function);
    return !pointer;
}

ALGO_APC_RET apc_anr_error(ALGO_ANR_RET error)
{
    static const ALGO_APC_RET codes[] = {
        ALGO_APC_RET_SUCCESS,
        ALGO_APC_RET_INIT_ERROR,
        ALGO_APC_RET_INVALID_HANDLE,
        ALGO_APC_RET_INVALID_SAMPLE_RATE,
        ALGO_APC_RET_INVALID_POINT_NUMBER,
        ALGO_APC_RET_INVALID_CHANNEL,
        ALGO_APC_ANR_RET_INVALID_ENABLE,
        ALGO_APC_ANR_RET_INVALID_MODE,
        ALGO_APC_ANR_RET_INVALID_INTENSITY,
        ALGO_APC_ANR_RET_INVALID_SMOOTH_LEVEL,
        ALGO_APC_ANR_RET_INVALID_CONVERGE_SPEED,
        ALGO_APC_RET_API_CONFLICT,
        ALGO_APC_RET_INVALID_CALLING,
        ALGO_APC_ANR_RET_INVALID_FILTER_MODE,
    };

    return (unsigned int)error < sizeof(codes) / sizeof(codes[0]) ? codes[error] : ALGO_APC_RET_FAILED;
}

ALGO_APC_RET apc_eq_error(ALGO_EQ_RET error)
{
    static const ALGO_APC_RET codes[] = {
        ALGO_APC_RET_SUCCESS,
        ALGO_APC_RET_INIT_ERROR,
        ALGO_APC_RET_INVALID_HANDLE,
        ALGO_APC_RET_INVALID_SAMPLE_RATE,
        ALGO_APC_RET_INVALID_POINT_NUMBER,
        ALGO_APC_RET_INVALID_CHANNEL,
        ALGO_APC_EQ_RET_INVALID_ENABLE,
        ALGO_APC_EQ_RET_INVALID_MODE,
        ALGO_APC_EQ_RET_INVALID_TABLE,
        ALGO_APC_HPF_RET_INVALID_ENABLE,
        ALGO_APC_HPF_RET_INVALID_MODE,
        ALGO_APC_HPF_RET_INVALID_TABLE,
    };

    return (unsigned int)error < sizeof(codes) / sizeof(codes[0]) ? codes[error] : ALGO_APC_RET_FAILED;
}

ALGO_APC_RET apc_agc_error(ALGO_AGC_RET error)
{
    static const ALGO_APC_RET codes[] = {
        ALGO_APC_RET_SUCCESS,
        ALGO_APC_RET_INIT_ERROR,
        ALGO_APC_RET_INVALID_HANDLE,
        ALGO_APC_RET_INVALID_SAMPLE_RATE,
        ALGO_APC_RET_INVALID_POINT_NUMBER,
        ALGO_APC_RET_INVALID_CHANNEL,
        ALGO_APC_AGC_RET_INVALID_ENABLE,
        ALGO_APC_AGC_RET_INVALID_MODE,
        ALGO_APC_AGC_RET_INVALID_COMPRESSION_RATIO,
        ALGO_APC_AGC_RET_INVALID_DROP_GAIN_MAX,
        ALGO_APC_AGC_RET_INVALID_GAIN_STEP,
        ALGO_APC_AGC_RET_INVALID_RELEASE_TIME,
        ALGO_APC_AGC_RET_INVALID_ATTACK_TIME,
        ALGO_APC_AGC_RET_INVALID_NOISE_GATE,
        ALGO_APC_AGC_RET_INVALID_NOISE_ATTENU,
        ALGO_APC_AGC_RET_INVALID_DROP_GAIN_LEVEL,
        ALGO_APC_AGC_RET_INVALID_GAIN_INFO,
    };

    return (unsigned int)error < sizeof(codes) / sizeof(codes[0]) ? codes[error] : ALGO_APC_RET_FAILED;
}

unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *apc_switch)
{
    unsigned int fft  = audio_fft_work_size(2 * APC_POINTS);
    unsigned int size = APC_OBJECT_SIZE + APC_NOISE_SIZE + fft;

    if (apc_no_pointer(apc_switch, __func__))
        return 0;
    if (apc_switch->anr_enable)
        size += APC_ANR_SIZE;
    if (apc_switch->eq_enable)
        size += APC_EQ_SIZE;
    if (apc_switch->agc_enable)
        size += APC_AGC_SIZE + 2 * fft;
    return size;
}

static int check_init(const AudioProcessInit *init)
{
    if (init->point_number != APC_POINTS)
    {
        ALGO_ERR("[APC]Fail! Unsupported point_number %d. This APC Lib only support point_number = %d.",
                 init->point_number, APC_POINTS);
        return -1;
    }
    if (init->channel < 1 || init->channel > APC_CHANNELS)
    {
        ALGO_ERR("[APC]Fail! Unsupported channel %d. This APC Lib only support mono or stereo.", init->channel);
        return -1;
    }
    switch ((unsigned int)init->sample_rate)
    {
        case IAA_APC_SAMPLE_RATE_8000:
        case IAA_APC_SAMPLE_RATE_16000:
        case IAA_APC_SAMPLE_RATE_32000:
        case IAA_APC_SAMPLE_RATE_48000:
            return 0;
        default:
            ALGO_ERR("[APC]Fail! Unsupported sample_rate %d. This APC Lib only support sample rate 8K 16K 48K.",
                     init->sample_rate);
            return -1;
    }
}

static void init_parts(struct apc_object *apc)
{
    AudioAnrInit anr_init = {apc->init.point_number, apc->init.channel, (IAA_ANR_SAMPLE_RATE)apc->init.sample_rate};
    AudioAgcInit agc_init = {apc->init.point_number, apc->init.channel, (IAA_AGC_SAMPLE_RATE)apc->init.sample_rate};
    int          hop      = agc_choose_hop(&agc_init);
    unsigned int channel;

    for (channel = 0; channel < apc->init.channel; channel++)
    {
        if (apc->anr)
        {
            ALGO_MSG("[ANR] Converge mode: Normal.");
            nr_init(&apc->anr->nr[channel], &anr_init);
        }
        if (apc->eq)
            eq_init(&apc->eq[channel], apc->init.sample_rate);
        if (apc->agc)
        {
            agc_level_init(&apc->agc->level[channel], hop, apc->init.point_number / hop);
            agc_spectrum_init(&apc->agc->spectrum[channel]);
        }
    }
    if (apc->agc)
    {
        apc->agc->init       = agc_init;
        apc->agc->fft.tables = apc->fft.tables;
        apc->agc->fft.points = apc->fft.points;
        audio_fft_init(&apc->agc->fft);
    }
}

APC_HANDLE IaaApc_Init(char *working_buffer_address, AudioProcessInit *audio_process_init,
                       AudioApcBufferConfig *apc_switch)
{
    struct apc_object *apc  = (struct apc_object *)working_buffer_address;
    char *             part = working_buffer_address + APC_OBJECT_SIZE;

    if (!apc || !audio_process_init || !apc_switch)
    {
        ALGO_ERR("[APC]Fail! The working_buffer_address or AudioProcessInit structure is NULL.");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        ALGO_ERR("[APC]****************** Fail! IC version check wrong, disable APC Lib **********************");
        return NULL;
    }
    ALGO_MSG("[APC]APC IC check pass. ver." APC_VERSION);
    ALGO_MSG("[APC]FFT mode: floating point mode.");
    memset(apc, 0, IaaApc_GetBufferSize(apc_switch));
    apc->magic = APC_MAGIC;
    if (check_init(audio_process_init))
    {
        ALGO_ERR("[APC]Fail! AudioProcessInit parameter error.");
        return NULL;
    }
    if (apc_switch->anr_enable)
    {
        apc->anr = (struct apc_anr *)part;
        part += APC_ANR_SIZE;
    }
    if (apc_switch->eq_enable)
    {
        apc->eq = (struct eq_state *)part;
        part += APC_EQ_SIZE;
    }
    if (apc_switch->agc_enable)
    {
        apc->agc = (struct agc_object *)part;
        part += APC_AGC_SIZE;
    }
    apc->init = *audio_process_init;
    ALGO_MSG("[APC]Point Number: %d", apc->init.point_number);
    ALGO_MSG("[APC]Channel: %d", apc->init.channel);
    ALGO_MSG("[APC]Sample rate: %d", apc->init.sample_rate);
    apc->gain_db    = GAIN_UNSET;
    apc->fft.tables = (ne10_fft_r2c_cfg_float32_t)part;
    apc->fft.points = 2 * APC_POINTS;
    audio_fft_init(&apc->fft);
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|                                   NEON ENABLE                                  |");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    init_parts(apc);
    eq_noise_init(&apc->noise);
    ALGO_MSG("[APC]APC internal initialize succeed");
    apc->initialized = 1;
    return apc;
}

APC_HANDLE IaaApc_Reset(char *working_buffer_address, AudioProcessInit *audio_process_init,
                        AudioApcBufferConfig *apc_switch)
{
    return IaaApc_Init(working_buffer_address, audio_process_init, apc_switch);
}

ALGO_APC_RET IaaApc_Free(APC_HANDLE handle)
{
    struct apc_object *apc = handle;
    int                i;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc->running)
        return ALGO_APC_RET_API_CONFLICT;
    audio_fft_free(&apc->fft);
    for (i = 0; i < APC_DUMP_COUNT; i++)
        eq_dump_close(&apc->dump[i]);
    apc->initialized = 0;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_SetHandleId(APC_HANDLE handle, int id)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (id > HANDLE_MAX)
    {
        ALGO_WRN("[_%s]Warning! The apc handle id exceed 100.", __func__);
        id = HANDLE_MAX;
    }
    if (id < 0)
    {
        ALGO_WRN("[_%s]Warning! The apc handle id is negative number.", __func__);
        id = 0;
    }
    apc->handle_id = id;
    ALGO_MSG("[_%s]Set the apc handle id as %d.", __func__, id);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetAPIVersion(unsigned short *major, unsigned short *minor)
{
    if (apc_no_pointer(major, __func__) || apc_no_pointer(minor, __func__))
        return ALGO_APC_RET_FAILED;
    *major = APC_VERSION_MAJOR;
    *minor = APC_VERSION_MINOR;
    ALGO_MSG("APC_API_VERSION: %d.%d", *major, *minor);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_InitialFilterEnable(APC_HANDLE handle, float gain)
{
    struct apc_object *apc = handle;
    int                enable;
    unsigned int       channel;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! Please enable NR before calling IaaApc_InitialFilterEnable.", __func__);
        return ALGO_APC_ANR_RET_INVALID_ENABLE;
    }
    if (!(gain >= 0.0f && gain <= 1.0f))
    {
        ALGO_ERR("[_%s]Fail! Initial Filter Gain should be [0~1]!", __func__);
        return ALGO_APC_RET_FAILED;
    }
    enable = gain > 0.0f;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        apc->anr->nr[channel].fade = enable;
        if (enable)
            apc->anr->nr[channel].fade_gain = gain;
    }
    ALGO_MSG("[APC]Initial Filter %s!", enable ? "enable" : "disable");
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_EnhanceNNBFMode(APC_HANDLE handle, APC_BF_HANDLE handle2, int is_enable)
{
    struct apc_object *apc = handle;

    if (!apc || !handle2)
    {
        ALGO_ERR("[_%s]Fail! The apc handle or apc_bf handle is NULL.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (is_enable != 0 && is_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! The is_enable should be set by 0 or 1.", __func__);
        return ALGO_APC_RET_FAILED;
    }
#ifdef CHIP_IFORD
    if (!apc->anr_config.anr_enable)
    {
        ALGO_ERR("[_%s]Fail! The nr module should be opened.", __func__);
        return ALGO_APC_RET_FAILED;
    }
#else
    if (!apc->anr || apc->anr->nr[0].filter_mode != ANR_MODE_NN)
    {
        ALGO_ERR("[_%s]Fail! The nr filter mode should be set by 5.", __func__);
        return ALGO_APC_RET_FAILED;
    }
#endif
    ALGO_WRN("[_%s]Warning! Current lib does not contain EnhanceNNBF mode.", __func__);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_NrReadJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (!apc || !apc->anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return apc ? APC_JSON_ERROR : ALGO_APC_RET_INVALID_HANDLE;
    }
    if (!jsonBuffer)
    {
        ALGO_ERR("[_%s]Fail! The json buffer is NULL.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    if (!jsonfile)
    {
        ALGO_ERR("[_%s]Fail! The path json file is invalid.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
        if (nr_read_json(&apc->anr->nr[channel], jsonBuffer, jsonfile, buffSize))
        {
            ALGO_ERR("[_%s]Fail! Channel %d read json file error.", __func__, channel + 1);
            return APC_JSON_ERROR;
        }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetJsonFileSize(char *jsonfile)
{
    return (ALGO_APC_RET)IaaAnr_GetJsonFileSize(jsonfile);
}

ALGO_APC_RET IaaApc_EnableComfortNoise(APC_HANDLE handle, int enable, int dB)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    eq_noise_enable(&apc->noise, enable, dB);
    ALGO_MSG("[APC] Comfort noise enable.");
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET check_filters(const struct apc_object *apc, const char *message, const char *function)
{
    if (apc_is_null(apc, function))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc->eq)
        return ALGO_APC_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! %s", function, message);
    return ALGO_APC_RET_FAILED;
}

ALGO_APC_RET IaaApc_FilterDesign(APC_HANDLE handle, int filter_cnt, AudioFilterConfig *filter_config)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_filters(apc, "Please initialize EQ buffer before IaaApc_FilterDesign.", __func__);

    if (ret)
        return ret;
    if (apc_no_pointer(filter_config, __func__) || eq_design(&apc->eq[0], filter_cnt, filter_config))
        return ALGO_APC_RET_FAILED;
    if (apc->init.channel == APC_CHANNELS)
        apc->eq[1] = apc->eq[0];
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_FilterApply(APC_HANDLE handle, short *pss_audio_in)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_filters(apc, "Please initialize EQ buffer before IaaApc_FilterApply.", __func__);
    unsigned int       channel;

    if (ret)
        return ret;
    if (apc_no_pointer(pss_audio_in, __func__))
        return ALGO_APC_RET_FAILED;
    for (channel = 0; channel < apc->init.channel; channel++)
        eq_apply_filters(&apc->eq[channel], apc->init.channel, pss_audio_in + channel);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_FilterFreqz(APC_HANDLE handle, float *frequency_response)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_filters(apc, "Need allocate buffer for EQ.", __func__);

    if (ret)
        return ret;
    if (apc_no_pointer(frequency_response, __func__))
        return ALGO_APC_RET_FAILED;
    eq_response(&apc->eq[0], frequency_response);
    return ALGO_APC_RET_SUCCESS;
}
