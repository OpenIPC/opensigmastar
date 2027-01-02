#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "apc_internal.h"
#include "audio_neon.h"

#define LN_10          2.302585092994046
#define GAIN_DB_MAX    120.0f
#define NOISE_POINTS   1024
#define SPEECH_FULL    129.0f
#define SPEECH_PERCENT 0.7751938f

static int update_dumps(struct apc_object *apc)
{
    static const char *const         variables[APC_DUMP_COUNT] = {"AUDIO_APC_DUMP", "AUDIO_ANR_DUMP", "AUDIO_EQ_DUMP",
                                                          "AUDIO_AGC_DUMP"};
    static const struct eq_dump_name names[APC_DUMP_COUNT]     = {
        {"APC", "APC", 1}, {"ANR", "NR", 0}, {"EQ", "EQ", 0}, {"AGC", "AGC", 0}};
    int level[APC_DUMP_COUNT];
    int other = 0;
    int i;

    for (i = 0; i < APC_DUMP_COUNT; i++)
    {
        level[i] = audio_dump_level(variables[i]);
        if (i != APC_DUMP && level[i] == 1)
            other = 1;
    }
    if (!level[APC_DUMP] && other)
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump export error.");
    for (i = 0; i < APC_DUMP_COUNT; i++)
        if (eq_dump_update(&apc->dump[i], level[i], &names[i], apc->handle_id))
            return -1;
    return 0;
}

static void process_spectrum(struct apc_object *apc, unsigned int channel, float *work)
{
    const struct eq_state *eq = apc->eq ? &apc->eq[channel] : NULL;

    if (apc->anr_config.anr_enable)
    {
        if (apc->anr->nr[channel].filter_mode != ANR_MODE_NN)
            nr_run(&apc->anr->nr[channel], work);
        memcpy(apc->nr_result.bins[channel], work, sizeof(apc->nr_result.bins[channel]));
    }
    if (eq && apc->eq_config.eq_enable)
        eq_apply_gain(eq, work);
    if (eq && apc->hpf_config.hpf_enable && apc->hpf_config.user_mode == EQ_HIGH_PASS_SPECTRUM)
        eq_apply_high_pass(eq, apc->hpf_config.cutoff_frequency, work);
    memcpy(apc->eq_result.bins[channel], work, sizeof(apc->eq_result.bins[channel]));
    if (apc->agc_config.agc_enable && apc->agc_config.user_mode == APC_AGC_SPECTRUM)
        agc_spectrum_process(apc->agc, channel, apc->processed[channel], work);
}

static ALGO_APC_RET process_channel(struct apc_object *apc, unsigned int channel, short *audio)
{
    unsigned int channels  = apc->init.channel;
    short *      frame     = apc->frame[channel];
    short *      processed = apc->processed[channel];

    eq_load_frame(frame, audio, channel, channels);
    if (apc->hpf_config.hpf_enable && apc->hpf_config.user_mode == EQ_HIGH_PASS_FIR
        && eq_run_high_pass(&apc->line[channel], apc->hpf_config.cutoff_frequency, frame + APC_POINTS))
        return ALGO_APC_HPF_RET_INVALID_TABLE;
    if (apc->anr_config.anr_enable && apc->anr->nr[channel].filter_mode == ANR_MODE_NN)
        anr_adapter_run(&apc->anr->adapter[channel], &apc->anr->nr[channel], frame + APC_POINTS,
                        apc->reduce_latency ? apc->direct[channel] : processed);
    else
        memcpy(processed, frame, sizeof(apc->processed[channel]));
    if (apc->reduce_latency)
        return ALGO_APC_RET_SUCCESS;
    eq_analyse(&apc->fft, processed, apc->work);
    process_spectrum(apc, channel, apc->work);
    eq_synthesize(&apc->fft, apc->work, apc->overlap[channel], audio + channel, channels);
    return ALGO_APC_RET_SUCCESS;
}

static void copy_direct(const struct apc_object *apc, short *audio)
{
    unsigned int channels = apc->init.channel;
    unsigned int channel;
    int          i;

    for (channel = 0; channel < channels; channel++)
        for (i = 0; i < APC_POINTS; i++)
            audio[i * channels + channel] = apc->direct[channel][APC_POINTS + i];
}

static void run_level_agc(struct apc_object *apc, short *audio)
{
    struct agc_object *agc = apc->agc;
    unsigned int       channel;

    if (agc->sample_count)
        agc->settled = 1;
    else
        agc->sample_count += APC_POINTS;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        float sum = apc->anr_config.anr_enable ? apc->anr->nr[channel].gain_sum : 0.0f;

        if (sum > 0.0f && (double)sum < 0.4)
            agc->settled = 1;
        agc_level_run(agc, channel, audio);
    }
}

static void write_result(struct apc_object *apc, struct apc_result *result, short *audio)
{
    unsigned int channels = apc->init.channel;
    unsigned int channel;

    for (channel = 0; channel < channels; channel++)
        eq_synthesize(&apc->fft, result->bins[channel], result->overlap[channel], audio + channel, channels);
}

static ALGO_APC_RET process(struct apc_object *apc, short *audio)
{
    unsigned int channels = apc->init.channel;
    short        result[APC_CHANNELS * APC_POINTS];
    ALGO_APC_RET ret = ALGO_APC_RET_SUCCESS;
    unsigned int channel;

    if (update_dumps(apc))
    {
        ALGO_ERR("[_IaaApc_Run]Fail! Debug dump init is error.");
        return ALGO_APC_RET_FAILED;
    }
    eq_dump_write(apc->dump[APC_DUMP].in, audio, channels);
    for (channel = 0; channel < channels && !ret; channel++)
        ret = process_channel(apc, channel, audio);
    if (ret)
        return ret;
    if (apc->reduce_latency)
        copy_direct(apc, audio);
    if (apc->dump[APC_DUMP_ANR].out && apc->anr_config.anr_enable)
    {
        write_result(apc, &apc->nr_result, result);
        eq_dump_write(apc->dump[APC_DUMP_ANR].out, result, channels);
    }
    if (apc->dump[APC_DUMP_EQ].out && apc->eq_config.eq_enable)
    {
        write_result(apc, &apc->eq_result, result);
        eq_dump_write(apc->dump[APC_DUMP_EQ].out, result, channels);
    }
    if (apc->agc_config.agc_enable)
    {
        if (apc->agc_config.user_mode == APC_AGC_LEVEL)
            run_level_agc(apc, audio);
        eq_dump_write(apc->dump[APC_DUMP_AGC].out, audio, channels);
    }
    if (apc->noise.enable)
        eq_noise_run(&apc->noise, &apc->fft, apc->work, audio, channels);
    eq_dump_write(apc->dump[APC_DUMP].out, audio, channels);
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET check_parts(const struct apc_object *apc)
{
    if (apc->anr_config.anr_enable && !apc->anr)
        ALGO_ERR("[ANR] Fail! ANR enable without allocated buffer.");
    else if ((apc->eq_config.eq_enable || apc->hpf_config.hpf_enable) && !apc->eq)
        ALGO_ERR("[EQ/HPF] Fail! EQ or HPF enable without allocated buffer.");
    else if (apc->agc_config.agc_enable && !apc->agc)
        ALGO_ERR("[AGC] Fail! AGC enable without allocated buffer.");
    else
        return ALGO_APC_RET_SUCCESS;
    return ALGO_APC_RET_FAILED;
}

ALGO_APC_RET IaaApc_Run(APC_HANDLE handle, short *pss_audio_in)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc->magic != APC_MAGIC)
    {
        ALGO_ERR("[_%s]Fail! The apc handle is dirty in IaaApc_Run.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc->running)
        return ALGO_APC_RET_API_CONFLICT;
    if (apc_no_pointer(pss_audio_in, __func__) || check_parts(apc))
        return ALGO_APC_RET_FAILED;
    apc->running = 1;
    ret          = process(apc, pss_audio_in);
    apc->running = 0;
    return ret;
}

ALGO_APC_RET IaaApc_GetNrResult(APC_HANDLE handle, short *nr_audio_out)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr || apc->anr_config.anr_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please enable or buffer allocate NR.", __func__);
        return ALGO_APC_ANR_RET_INVALID_ENABLE;
    }
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc_no_pointer(nr_audio_out, __func__))
        return ALGO_APC_RET_FAILED;
    write_result(apc, &apc->nr_result, nr_audio_out);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetNrEqResult(APC_HANDLE handle, short *nr_eq_audio_out)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->eq)
    {
        ALGO_ERR("[_%s]Fail! Please allocate EQ buffer.", __func__);
        return ALGO_APC_EQ_RET_INVALID_ENABLE;
    }
    if (apc->eq_config.eq_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please enable EQ.", __func__);
        return ALGO_APC_EQ_RET_INVALID_ENABLE;
    }
    if (apc->hpf_config.hpf_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please enable HPF.", __func__);
        return ALGO_APC_HPF_RET_INVALID_ENABLE;
    }
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc_no_pointer(nr_eq_audio_out, __func__))
        return ALGO_APC_RET_FAILED;
    write_result(apc, &apc->eq_result, nr_eq_audio_out);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_NrEstimateReferAec(APC_HANDLE handle, short *aec_in)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
#ifdef CHIP_IFORD
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! ANR buffer does not allocate.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    if (!apc->anr_config.anr_enable || apc->anr_config.anr_filter_mode == ANR_MODE_NN)
    {
        ALGO_WRN("[_%s]Warning! Need enable ANR in filter mode 0~4.", __func__);
        return ALGO_APC_RET_SUCCESS;
    }
#else
    if (!apc->anr || apc->anr_config.anr_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! ANR buffer does not allocate.", __func__);
        return ALGO_APC_RET_SUCCESS;
    }
#endif
    if (apc_no_pointer(aec_in, __func__))
        return ALGO_APC_RET_FAILED;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        struct nr_state *nr = &apc->anr->nr[channel];

        nr->has_reference = 1;
        eq_load_frame(apc->reference[channel], aec_in, channel, apc->init.channel);
        eq_analyse(&apc->fft, apc->reference[channel], nr->reference);
    }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetVadOut(APC_HANDLE handle, int *speech_probability)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! Need allocate buffer for ANR.", __func__);
        return ALGO_APC_RET_INVALID_CALLING;
    }
    if ((unsigned int)apc->anr_config.anr_filter_mode > ANR_MODE_NN)
    {
        ALGO_ERR("[_%s]Fail! NR filter mode error.", __func__);
        return ALGO_APC_ANR_RET_INVALID_FILTER_MODE;
    }
    if (apc->anr_config.anr_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please enable NR.", __func__);
        return ALGO_APC_EQ_RET_INVALID_ENABLE;
    }
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc_no_pointer(speech_probability, __func__))
        return ALGO_APC_RET_FAILED;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        float level   = nr_speech_level(&apc->anr->nr[channel]);
        float percent = level * SPEECH_PERCENT;
        int   value   = level > SPEECH_FULL ? 100 : (int)(percent < 0.0f ? 0.0f : percent);

        *speech_probability = (*speech_probability * (int)channel + value) / (int)(channel + 1);
    }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_ApplyDigitalGain(APC_HANDLE handle, short *pss_audio_in, float gain_value)
{
    struct apc_object *apc = handle;
    unsigned int       i;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc->running)
        return ALGO_APC_RET_API_CONFLICT;
    if (!pss_audio_in)
    {
        ALGO_ERR("[_%s]Fail! Input data is NULL in IaaApc_ApplyDigitalGain.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    if (!(gain_value >= -GAIN_DB_MAX && gain_value <= GAIN_DB_MAX))
    {
        ALGO_ERR("[_%s]Fail! Gain value out of range in IaaApc_ApplyDigitalGain.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    if (gain_value != apc->gain_db)
    {
        apc->gain_db = gain_value;
        apc->gain    = (float)exp((double)(gain_value * 0.05f) * LN_10);
    }
    for (i = 0; i < apc->init.channel * APC_POINTS; i++)
        pss_audio_in[i] = audio_to_sample((float)pss_audio_in[i] * apc->gain);
    return ALGO_APC_RET_SUCCESS;
}

static float find_rms(const float *samples, int count)
{
    float32x4_t lanes = vdupq_n_f32(0.0f);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t value = vld1q_f32(samples + i);

        lanes = vaddq_f32(lanes, vmulq_f32(value, value));
    }
    sum = audio_sum_lanes(lanes);
    for (; i < count; i++)
        sum = sum + samples[i] * samples[i];
    return (float)sqrt((double)(sum / (float)count));
}

ALGO_APC_RET IaaApc_ApplyComfortNoise(CngStruct cng_para, short *pss_audio_in)
{
    float level = (float)(exp((double)((float)cng_para.energy_dbfs * 0.05f) * LN_10) * 32767.0);
    int   count = cng_para.point_number;
    float noise[NOISE_POINTS];
    float scale;
    int   i;

    if (count > NOISE_POINTS)
    {
        ALGO_ERR("[_%s]Fail! Unsupported point_number %d.", __func__, count);
        return ALGO_APC_RET_INVALID_POINT_NUMBER;
    }
    if (count <= 0)
        return ALGO_APC_RET_SUCCESS;
    if (apc_no_pointer(pss_audio_in, __func__))
        return ALGO_APC_RET_FAILED;
    for (i = 0; i < count; i++)
        noise[i] = (float)rand() * 0x1p-30f - 1.0f;
    scale = level / find_rms(noise, count);
    for (i = 0; i < count; i++)
    {
        int value = (int)(noise[i] * scale);

        if (cng_para.channel_num == APC_CHANNELS)
        {
            pss_audio_in[2 * i]     = (short)(pss_audio_in[2 * i] + value);
            pss_audio_in[2 * i + 1] = (short)(pss_audio_in[2 * i + 1] + value);
        }
        else
            pss_audio_in[i] = (short)(pss_audio_in[i] + value);
    }
    return ALGO_APC_RET_SUCCESS;
}
