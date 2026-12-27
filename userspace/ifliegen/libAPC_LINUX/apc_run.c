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

static void process_spectrum(struct apc_object *apc, unsigned int channel, float *work)
{
    const struct eq_state *eq     = apc->eq ? &apc->eq[channel] : NULL;
    const AudioHpfConfig * hpf    = &apc->hpf_config;
    int                    bypass = apc->debug[APC_DUMP_EQ].bypass;

    if (apc->anr_config.anr_enable)
    {
        if (apc->anr->nr[channel].filter_mode != ANR_MODE_NN)
            nr_run(&apc->anr->nr[channel], work);
        anr_gains_apply(&apc->filter, channel, work);
        memcpy(apc->nr_result.bins[channel], work, sizeof(apc->nr_result.bins[channel]));
    }
    if (eq && !bypass && apc->eq_config.eq_enable)
        eq_apply_gain(eq, work);
    if (eq && !bypass && hpf->hpf_enable && hpf->user_mode == EQ_HIGH_PASS_SPECTRUM)
        eq_apply_high_pass(eq, hpf->cutoff_frequency, work);
    if (apc->eq_config.eq_enable || hpf->hpf_enable)
        memcpy(apc->eq_result.bins[channel], work, sizeof(apc->eq_result.bins[channel]));
    if (apc->agc_config.agc_enable && apc->agc_config.user_mode == APC_AGC_SPECTRUM
        && !apc->debug[APC_DUMP_AGC].bypass)
        agc_spectrum_process(apc->agc, channel, apc->processed[channel], work);
}

static ALGO_APC_RET process_channel(struct apc_object *apc, unsigned int channel, short *audio)
{
    const AudioHpfConfig *hpf       = &apc->hpf_config;
    unsigned int          channels  = apc->init.channel;
    struct nr_state *     nr        = apc->anr_config.anr_enable ? &apc->anr->nr[channel] : NULL;
    int                   network   = nr && nr->filter_mode == ANR_MODE_NN;
    short *               frame     = apc->frame[channel];
    short *               processed = apc->processed[channel];
    short *               direct    = apc->direct[channel];
    const short *         window    = processed;
    int                   i;

    eq_load_frame(frame, audio, channel, channels);
    if (hpf->hpf_enable && hpf->user_mode == EQ_HIGH_PASS_FIR && !apc->debug[APC_DUMP_EQ].bypass
        && eq_run_high_pass(&apc->line[channel], hpf->cutoff_frequency, frame + APC_POINTS))
        return ALGO_APC_HPF_RET_INVALID_TABLE;
    if (nr)
    {
        nr->debug.bypass = apc->debug[APC_DUMP_ANR].bypass;
        anr_gains_count(&apc->filter, channel);
    }
    if (network && apc->reduce_latency)
    {
        anr_adapter_run(&apc->anr->adapter[channel], nr, frame + APC_POINTS, direct);
        for (i = 0; i < APC_POINTS; i++)
            audio[i * channels + channel] = direct[APC_POINTS + i];
        return ALGO_APC_RET_SUCCESS;
    }
    if (network)
    {
        anr_adapter_run(&apc->anr->adapter[channel], nr, frame + APC_POINTS, processed);
        window = anr_gains_window(&apc->filter, channel, nr->sample_rate, processed);
    }
    else
        memcpy(processed, frame, sizeof(apc->processed[channel]));
    eq_analyse(&apc->fft, window, apc->work);
    process_spectrum(apc, channel, apc->work);
    eq_synthesize(&apc->fft, apc->work, apc->overlap[channel], audio + channel, channels);
    return ALGO_APC_RET_SUCCESS;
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
        if (!apc->debug[APC_DUMP_AGC].bypass)
            agc_level_run(agc, channel, audio);
    }
}

static void write_result(struct apc_object *apc, struct apc_result *result, short *audio)
{
    unsigned int channels = apc->init.channel;
    unsigned int channel;

    for (channel = 0; channel < channels; channel++)
    {
        if (apc->reduce_latency)
            eq_analyse(&apc->fft, apc->direct[channel], result->bins[channel]);
        eq_synthesize(&apc->fft, result->bins[channel], result->overlap[channel], audio + channel, channels);
    }
}

static void dump_result(struct apc_object *apc, enum apc_dump dump, struct apc_result *result)
{
    short audio[APC_CHANNELS * APC_POINTS];

    write_result(apc, result, audio);
    apc_write_dump(apc, apc->dump_out[dump], audio);
}

ALGO_APC_RET apc_set_gain(struct apc_object *apc, float db)
{
    if (!(db >= -GAIN_DB_MAX && db <= GAIN_DB_MAX))
    {
        ALGO_ERR("[APC_GainValueCheck]Fail! Gain value out of range in IaaApc_ApplyDigitalGain.");
        return ALGO_APC_RET_FAILED;
    }
    if (db != apc->gain_db)
    {
        apc->gain_db = db;
        apc->gain    = (float)exp((double)(db * 0.05f) * LN_10);
    }
    return ALGO_APC_RET_SUCCESS;
}

void apc_apply_gain(const struct apc_object *apc, short *audio)
{
    unsigned int i;

    if (apc->debug[APC_DUMP].bypass || apc->gain == 1.0f)
        return;
    for (i = 0; i < apc->init.channel * APC_POINTS; i++)
        audio[i] = audio_to_sample((float)audio[i] * apc->gain);
}

static ALGO_APC_RET process(struct apc_object *apc, short *audio)
{
    unsigned int channels = apc->init.channel;
    ALGO_APC_RET ret      = ALGO_APC_RET_SUCCESS;
    unsigned int channel;

    if (apc_update_dumps(apc))
    {
        ALGO_ERR("[_IaaApc_Run]Fail! Debug dump init is error.");
        return ALGO_APC_RET_FAILED;
    }
    apc_write_dump(apc, apc->dump_in[APC_DUMP], audio);
    anr_gains_next(&apc->filter);
    apc_set_gain(apc, apc->pre_gain_db);
    apc_apply_gain(apc, audio);
    for (channel = 0; channel < channels && !ret; channel++)
        ret = process_channel(apc, channel, audio);
    if (ret)
        return ret;
    if (apc->dump_out[APC_DUMP_ANR] && apc->anr_config.anr_enable)
        dump_result(apc, APC_DUMP_ANR, &apc->nr_result);
    if (apc->dump_out[APC_DUMP_EQ] && apc->eq_config.eq_enable)
        dump_result(apc, APC_DUMP_EQ, &apc->eq_result);
    if (apc->agc_config.agc_enable)
    {
        if (apc->agc_config.user_mode == APC_AGC_LEVEL)
            run_level_agc(apc, audio);
        apc_write_dump(apc, apc->dump_out[APC_DUMP_AGC], audio);
    }
    if (apc->noise.enable && !apc->debug[APC_DUMP].bypass)
        eq_noise_run(&apc->noise, &apc->fft, apc->work, audio, channels);
    apc_set_gain(apc, apc->post_gain_db);
    apc_apply_gain(apc, audio);
    apc_write_dump(apc, apc->dump_out[APC_DUMP], audio);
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

    if (apc_is_null(apc, __func__) || apc_no_pointer(pss_audio_in, __func__))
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
    if (check_parts(apc))
        return ALGO_APC_RET_FAILED;
    apc->running = 1;
    ret          = process(apc, pss_audio_in);
    apc->running = 0;
    return ret;
}

ALGO_APC_RET IaaApc_GetNrResult(APC_HANDLE handle, short *nr_audio_out)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__) || apc_no_pointer(nr_audio_out, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr || apc->anr_config.anr_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please enable or buffer allocate NR.", __func__);
        return ALGO_APC_ANR_RET_INVALID_ENABLE;
    }
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    write_result(apc, &apc->nr_result, nr_audio_out);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetNrEqResult(APC_HANDLE handle, short *nr_eq_audio_out)
{
    struct apc_object *apc = handle;

    if (apc_is_null(apc, __func__) || apc_no_pointer(nr_eq_audio_out, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->eq || apc->eq_config.eq_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please %s.", __func__, apc->eq ? "enable EQ" : "allocate EQ buffer");
        return ALGO_APC_EQ_RET_INVALID_ENABLE;
    }
    if (apc->hpf_config.hpf_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Please enable HPF.", __func__);
        return ALGO_APC_HPF_RET_INVALID_ENABLE;
    }
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    write_result(apc, &apc->eq_result, nr_eq_audio_out);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_NrEstimateReferAec(APC_HANDLE handle, short *aec_in)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (apc_is_null(apc, __func__) || apc_no_pointer(aec_in, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! ANR buffer does not allocate.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    if (!apc->anr_config.anr_enable)
    {
        ALGO_WRN("[_%s]Warning! Need enable ANR.", __func__);
        return ALGO_APC_RET_SUCCESS;
    }
    if (apc->anr_config.anr_filter_mode == ANR_MODE_NN)
    {
        ALGO_WRN("[_%s]Warning! Only support anr filter mode 0~4.", __func__);
        return ALGO_APC_RET_SUCCESS;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        struct nr_state *nr = &apc->anr->nr[channel];

        nr->has_reference = 1;
        eq_load_frame(nr->reference_frame, aec_in, channel, apc->init.channel);
        eq_analyse(&apc->fft, nr->reference_frame, nr->reference);
    }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetVadOut(APC_HANDLE handle, int *speech_probability)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (apc_is_null(apc, __func__) || apc_no_pointer(speech_probability, __func__))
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

    if (apc_is_null(apc, __func__) || apc_no_pointer(pss_audio_in, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc->running)
        return ALGO_APC_RET_API_CONFLICT;
    if (apc_set_gain(apc, gain_value))
        return ALGO_APC_RET_FAILED;
    apc_apply_gain(apc, pss_audio_in);
    return ALGO_APC_RET_SUCCESS;
}

static float find_energy(const float *samples, int count)
{
    float32x4_t lanes = vdupq_n_f32(0.0f);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
        lanes = vfmaq_f32(lanes, vld1q_f32(samples + i), vld1q_f32(samples + i));
    sum = audio_sum_lanes(lanes);
    for (; i < count; i++)
        sum = fmaf(samples[i], samples[i], sum);
    return sum;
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
        return ALGO_APC_RET_INVALID_HANDLE;
    for (i = 0; i < count; i++)
        noise[i] = fmaf((float)rand(), 0x1p-30f, -1.0f);
    scale = level * sqrtf((float)count / find_energy(noise, count));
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
