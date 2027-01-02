#include <string.h>

#include "eq_internal.h"

#define EQ_MAGIC       0x30513057
#ifdef CHIP_IFORD
#define EQ_BUFFER_SIZE 14268
#ifndef EQ_VERSION
#define EQ_VERSION     "2024.0529.0000"
#endif
#else
#define EQ_BUFFER_SIZE 14044
#define EQ_VERSION     "2023.1107.0000"
#endif
#define HANDLE_MAX     100

_Static_assert(sizeof(struct eq_object) <= EQ_BUFFER_SIZE, "size of the EQ object");

static const struct eq_dump_name dump_name = {"EQ", "EQ", 1};

static int check_init(const AudioEqInit *init)
{
    if (init->point_number != EQ_POINTS)
    {
        ALGO_ERR("[EQ]Fail! This EQ Lib only support point_number = %d.", EQ_POINTS);
        return -1;
    }
    if (init->channel < 1 || init->channel > EQ_CHANNELS)
    {
        ALGO_ERR("[EQ]Fail! This EQ Lib only support mono or stereo.");
        return -1;
    }
    switch ((unsigned int)init->sample_rate)
    {
        case IAA_EQ_SAMPLE_RATE_8000:
        case IAA_EQ_SAMPLE_RATE_16000:
        case IAA_EQ_SAMPLE_RATE_32000:
        case IAA_EQ_SAMPLE_RATE_48000:
            return 0;
        default:
            ALGO_ERR("[EQ]Fail! This EQ Lib only support sample rate 8K 16K 48K.");
            return -1;
    }
}

static int is_null(const struct eq_object *object, const char *function)
{
    if (!object)
        ALGO_ERR("[_%s]Fail! The eq handle is NULL.", function);
    return !object;
}

static ALGO_EQ_RET check_pointer(const void *pointer, const char *function)
{
    if (pointer)
        return ALGO_EQ_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! The parameter is NULL.", function);
    return ALGO_EQ_RET_FAILED;
}

static ALGO_EQ_RET check_ready(const struct eq_object *object, int ready, const char *state, const char *function)
{
    if (object->magic == EQ_MAGIC && ready)
        return ALGO_EQ_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! Need %s before %s.", function, state, function);
    return ALGO_EQ_RET_INVALID_CALLING;
}

unsigned int IaaEq_GetBufferSize(void)
{
    return EQ_BUFFER_SIZE + audio_fft_work_size(2 * EQ_POINTS);
}

EQ_HANDLE IaaEq_Init(char *working_buffer_address, AudioEqInit *eq_init_config)
{
    struct eq_object *object = (struct eq_object *)working_buffer_address;
    unsigned int      channel;

    if (!object || !eq_init_config)
    {
        ALGO_ERR("[EQ]Fail! The workingBufferAddress or eq_init is NULL.");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        ALGO_ERR("[EQ]****************** Fail! IC version check wrong, disable EQ Lib **********************");
        return NULL;
    }
    ALGO_MSG("[EQ]EQ IC check pass. ver." EQ_VERSION);
    ALGO_MSG("[EQ]FFT mode: floating point mode.");
    memset(object, 0, IaaEq_GetBufferSize());
    object->magic = EQ_MAGIC;
    if (check_init(eq_init_config))
    {
        ALGO_ERR("[EQ]Fail! The eq_init parameter error.");
        return NULL;
    }
    object->init = *eq_init_config;
    ALGO_MSG("[EQ]Point Number: %d", object->init.point_number);
    ALGO_MSG("[EQ]Channel: %d", object->init.channel);
    ALGO_MSG("[EQ]Sample rate: %d", object->init.sample_rate);
    object->fft.tables = (ne10_fft_r2c_cfg_float32_t)(working_buffer_address + EQ_BUFFER_SIZE);
    object->fft.points = 2 * EQ_POINTS;
    audio_fft_init(&object->fft);
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|                                   NEON ENABLE                                  |");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    for (channel = 0; channel < object->init.channel; channel++)
        eq_init(&object->eq[channel], object->init.sample_rate);
    eq_noise_init(&object->noise);
    if (eq_dump_update(&object->dump, audio_dump_level("AUDIO_EQ_DUMP"), &dump_name, object->handle_id))
    {
        ALGO_ERR("[_%s]Fail! Debug dump init in IaaEq_Init error.", __func__);
        return NULL;
    }
    ALGO_MSG("[EQ]EQ internal initialize succeed.");
    object->initialized = 1;
    return object;
}

EQ_HANDLE IaaEq_Reset(char *working_buffer_address, AudioEqInit *eq_init_config)
{
    return IaaEq_Init(working_buffer_address, eq_init_config);
}

ALGO_EQ_RET IaaEq_Config(EQ_HANDLE handle, AudioHpfConfig *hpf_config, AudioEqConfig *eq_config)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret;
    unsigned int      channel;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    ret = check_ready(object, object->initialized, "init", __func__);
    if (ret)
        return ret;
    if (check_pointer(hpf_config, __func__) || check_pointer(eq_config, __func__))
        return ALGO_EQ_RET_FAILED;
    object->config           = *eq_config;
    object->high_pass_config = *hpf_config;
    for (channel = 0; channel < object->init.channel; channel++)
    {
        if (!eq_config->eq_enable)
            break;
        ret = eq_configure(&object->eq[channel], eq_config);
        if (ret)
        {
            ALGO_ERR("[EQ]Fail! Config fail.");
            return ret;
        }
    }
    for (channel = 0; channel < object->init.channel; channel++)
    {
        if (!hpf_config->hpf_enable || !hpf_config->user_mode)
            break;
        ret = eq_configure_high_pass(&object->eq[channel], hpf_config->cutoff_frequency);
        if (ret)
        {
            ALGO_ERR("[HPF]Fail! Config fail.");
            return ret;
        }
    }
    object->configured = 1;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_GetConfig(EQ_HANDLE handle, AudioEqInit *eq_init_config, AudioHpfConfig *hpf_config,
                            AudioEqConfig *eq_config)
{
    const struct eq_object *object = handle;
    ALGO_EQ_RET             ret;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    ret = check_ready(object, object->configured, "config", __func__);
    if (ret)
        return ret;
    if (check_pointer(eq_init_config, __func__) || check_pointer(hpf_config, __func__)
        || check_pointer(eq_config, __func__))
        return ALGO_EQ_RET_FAILED;
    *eq_init_config = object->init;
    *hpf_config     = object->high_pass_config;
    *eq_config      = object->config;
    return ALGO_EQ_RET_SUCCESS;
}

static ALGO_EQ_RET process_channel(struct eq_object *object, unsigned int channel, short *audio)
{
    const AudioHpfConfig *high_pass = &object->high_pass_config;
    const struct eq_state *eq       = &object->eq[channel];
    short *                frame    = object->frame[channel];
    unsigned int           channels = object->init.channel;
    float *                work     = object->work;

    eq_load_frame(frame, audio, channel, channels);
    if (high_pass->hpf_enable && high_pass->user_mode == EQ_HIGH_PASS_FIR
        && eq_run_high_pass(&object->line[channel], high_pass->cutoff_frequency, frame + EQ_POINTS))
        return ALGO_HPF_RET_INVALID_TABLE;
    eq_analyse(&object->fft, frame, work);
    if (object->config.eq_enable)
        eq_apply_gain(eq, work);
    if (high_pass->hpf_enable && high_pass->user_mode == EQ_HIGH_PASS_SPECTRUM)
        eq_apply_high_pass(eq, high_pass->cutoff_frequency, work);
    eq_synthesize(&object->fft, work, object->overlap[channel], audio + channel, channels);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_Run(EQ_HANDLE handle, short *pss_audio_in)
{
    struct eq_object *object = handle;
    unsigned int      channel;
    ALGO_EQ_RET       ret;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (object->magic != EQ_MAGIC)
    {
        ALGO_ERR("[_%s]Fail! The eq handle is dirty in IaaEq_Run.", __func__);
        return ALGO_EQ_RET_INVALID_HANDLE;
    }
    ret = check_ready(object, object->configured, "config", __func__);
    if (ret)
        return ret;
    if (check_pointer(pss_audio_in, __func__))
        return ALGO_EQ_RET_FAILED;
    if (object->running)
        return ALGO_EQ_RET_API_CONFLICT;
    if (eq_dump_update(&object->dump, audio_dump_level("AUDIO_EQ_DUMP"), &dump_name, object->handle_id))
    {
        ALGO_ERR("[_%s]Fail! Debug dump init in IaaEq_Run error.", __func__);
        return ALGO_EQ_RET_FAILED;
    }
    object->running = 1;
    eq_dump_write(object->dump.in, pss_audio_in, object->init.channel);
    for (channel = 0; channel < object->init.channel && !ret; channel++)
        ret = process_channel(object, channel, pss_audio_in);
    if (!ret)
    {
        if (object->noise.enable)
            eq_noise_run(&object->noise, &object->fft, object->work, pss_audio_in, object->init.channel);
        eq_dump_write(object->dump.out, pss_audio_in, object->init.channel);
    }
    object->running = 0;
    return ret;
}

ALGO_EQ_RET IaaEq_Free(EQ_HANDLE handle)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    ret = check_ready(object, object->initialized, "init", __func__);
    if (ret)
        return ret;
    if (object->running)
        return ALGO_EQ_RET_API_CONFLICT;
    audio_fft_free(&object->fft);
    eq_dump_close(&object->dump);
    object->initialized = 0;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterDesign(EQ_HANDLE handle, int filter_cnt, AudioFilterConfig *filter_config)
{
    struct eq_object *object = handle;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (check_ready(object, object->initialized, "init", __func__) || check_pointer(filter_config, __func__)
        || eq_design(&object->eq[0], filter_cnt, filter_config))
        return ALGO_EQ_RET_FAILED;
    if (object->init.channel == EQ_CHANNELS)
        object->eq[1] = object->eq[0];
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterApply(EQ_HANDLE handle, short *pss_audio_in)
{
    struct eq_object *object = handle;
    unsigned int      channel;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (check_ready(object, object->initialized, "init", __func__) || check_pointer(pss_audio_in, __func__))
        return ALGO_EQ_RET_FAILED;
    for (channel = 0; channel < object->init.channel; channel++)
        eq_apply_filters(&object->eq[channel], object->init.channel, pss_audio_in + channel);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterFreqz(EQ_HANDLE handle, float *frequency_response)
{
    struct eq_object *object = handle;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (check_ready(object, object->initialized, "init", __func__) || check_pointer(frequency_response, __func__))
        return ALGO_EQ_RET_FAILED;
    eq_response(&object->eq[0], frequency_response);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_SetHandleId(EQ_HANDLE handle, int id)
{
    struct eq_object *object = handle;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (id > HANDLE_MAX)
    {
        ALGO_WRN("[_%s]Warning! The eq handle id exceed 100.", __func__);
        id = HANDLE_MAX;
    }
    if (id < 0)
    {
        ALGO_WRN("[_%s]Warning! The eq handle id is negative number.", __func__);
        id = 0;
    }
    object->handle_id = id;
    ALGO_MSG("[_%s]Set the eq handle id as %d.", __func__, id);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_EnableComfortNoise(EQ_HANDLE handle, int enable, int dB)
{
    struct eq_object *object = handle;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    eq_noise_enable(&object->noise, enable, dB);
    ALGO_MSG("[EQ] Comfort noise enable.");
    return ALGO_EQ_RET_SUCCESS;
}
