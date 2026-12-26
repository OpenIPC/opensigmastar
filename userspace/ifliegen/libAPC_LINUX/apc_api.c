#include <string.h>

#include "apc_internal.h"

#define APC_VERSION_MAJOR 2
#define APC_VERSION_MINOR 9
#define APC_OBJECT_SIZE   42468
#define APC_ANR_SIZE      344896
#define APC_EQ_SIZE       5176
#define APC_AGC_SIZE      31728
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
    int          hop = agc_choose_hop(&apc->init);
    unsigned int channel;

    for (channel = 0; channel < apc->init.channel; channel++)
    {
        if (apc->anr)
        {
            ALGO_MSG("[ANR] Converge mode: Normal.");
            nr_init(&apc->anr->nr[channel], &apc->init);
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
        apc->agc->init       = apc->init;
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
    int                i;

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
    ALGO_MSG("[APC]APC IC check pass. ver.2025.0709.0000");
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
    for (i = 0; i < APC_DUMP_COUNT; i++)
        audio_debug_init(&apc->debug[i]);
    anr_gains_init(&apc->filter, audio_process_init->sample_rate);
    apc->init = *audio_process_init;
    ALGO_MSG("[APC]Point Number: %d", apc->init.point_number);
    ALGO_MSG("[APC]Channel: %d", apc->init.channel);
    ALGO_MSG("[APC]Sample rate: %d", apc->init.sample_rate);
    apc->gain_db    = GAIN_UNSET;
    apc->gain       = 1.0f;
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
    struct apc_object *apc = (struct apc_object *)working_buffer_address;

    if (apc && audio_process_init && apc_switch && apc->magic == APC_MAGIC && apc->initialized)
        apc_close_dumps(apc);
    return IaaApc_Init(working_buffer_address, audio_process_init, apc_switch);
}

ALGO_APC_RET IaaApc_Free(APC_HANDLE handle)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc->running)
        return ALGO_APC_RET_API_CONFLICT;
    audio_fft_free(&apc->fft);
    apc_close_dumps(apc);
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
        return ALGO_APC_RET_INVALID_HANDLE;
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
    struct apc_object *     apc   = handle;
    const struct anr_gains *gains = handle2;

    if (apc_is_null(apc, __func__) || apc_no_pointer(gains, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (is_enable != 0 && is_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! The is_enable should be set by 0 or 1.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    if (!apc->anr_config.anr_enable)
    {
        ALGO_ERR("[_%s]Fail! The nr module should be opened.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    if (anr_gains_set(&apc->filter, gains, is_enable, apc->init.sample_rate, apc->anr_config.anr_filter_mode,
                      __func__))
        return ALGO_APC_RET_FAILED;
    if (gains->type == ANR_GAINS_WITHOUT_ANR)
        apc->anr_config.anr_enable = 0;
    if (is_enable || gains->type == ANR_GAINS_WITHOUT_ANR)
    {
        apc->reduce_latency                     = 0;
        apc->anr->nr[0].network.has_extra_gains = 0;
        apc->anr->nr[1].network.has_extra_gains = 0;
    }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_EnableAutoSmooth(APC_HANDLE handle, int enable)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! Need allocate buffer for ANR.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
        apc->anr->nr[channel].auto_smooth = enable;
    ALGO_MSG("[APC] AutoSmooth enable.");
    return ALGO_APC_RET_SUCCESS;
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

static ALGO_APC_RET check_filters(const struct apc_object *apc, const void *parameter, const char *function)
{
    if (apc_is_null(apc, function) || apc_no_pointer(parameter, function))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc->eq)
        return ALGO_APC_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! Please initialize EQ buffer before %s.", function, function);
    return ALGO_APC_RET_FAILED;
}

ALGO_APC_RET IaaApc_FilterDesign(APC_HANDLE handle, int filter_cnt, AudioFilterConfig *filter_config)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_filters(apc, filter_config, __func__);

    if (ret)
        return ret;
    if (filter_cnt < 1 || filter_cnt > EQ_FILTERS)
    {
        ALGO_ERR("[_%s]Fail! Index of filter must be from 1 to %d.", __func__, EQ_FILTERS);
        return ALGO_APC_RET_FAILED;
    }
    if (eq_check_filter(&apc->eq[0], filter_config))
        return ALGO_APC_RET_FAILED;
    eq_design(&apc->eq[0], filter_cnt, filter_config);
    if (apc->init.channel == APC_CHANNELS)
        apc->eq[1] = apc->eq[0];
    apc->designed = 1;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_FilterApply(APC_HANDLE handle, short *pss_audio_in)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_filters(apc, pss_audio_in, __func__);
    unsigned int       channel;

    if (ret)
        return ret;
    if (apc_update_dumps(apc))
    {
        ALGO_ERR("[_%s]Fail! Debug dump init is error.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    apc_write_dump(apc, apc->dump_in[APC_DUMP_FILTER], pss_audio_in);
    if (apc->eq_config.eq_enable && !apc->debug[APC_DUMP_EQ].bypass)
        for (channel = 0; channel < apc->init.channel; channel++)
            eq_apply_filters(&apc->eq[channel], apc->init.channel, pss_audio_in + channel);
    apc_write_dump(apc, apc->dump_out[APC_DUMP_FILTER], pss_audio_in);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_FilterFreqz(APC_HANDLE handle, float *frequency_response)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_filters(apc, frequency_response, __func__);

    if (ret)
        return ret;
    eq_response(&apc->eq[0], frequency_response);
    return ALGO_APC_RET_SUCCESS;
}
