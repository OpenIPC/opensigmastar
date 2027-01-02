#include "apc_internal.h"

static AudioApcBufferConfig only_anr = {.anr_enable = 1};
static AudioApcBufferConfig only_eq  = {.eq_enable = 1};
static AudioApcBufferConfig only_agc = {.agc_enable = 1};

static int finish_config(int result, const char *name)
{
    if (!result)
        return 0;
    ALGO_MSG("[%s] Config Fail!!", name);
    return -1;
}

static struct apc_object *check_handle(void *handle, const char *kind, const char *name)
{
    if (!handle)
        ALGO_MSG("[%s]The %s handle is NULL\t", name, kind);
    return handle;
}

static void release(void *handle, const char *kind, const char *name)
{
    struct apc_object *apc = check_handle(handle, kind, name);

    if (apc)
        apc->initialised = 0;
}

unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *enable)
{
    unsigned int size = sizeof(struct apc_object) + ne10_fft_size_r2c_float32(APC_WINDOW);

    if (enable->anr_enable)
        size += sizeof(struct apc_nr);
    if (enable->eq_enable)
        size += sizeof(struct apc_eq);
    if (enable->agc_enable)
        size += sizeof(struct apc_leveller);
    return size;
}

APC_HANDLE IaaApc_Init(char *working_buffer, AudioProcessInit *init, AudioApcBufferConfig *enable)
{
    return apc_start(working_buffer, init, enable, "APC", "audio_process_init");
}

APC_HANDLE IaaApc_Reset(char *working_buffer, AudioProcessInit *init, AudioApcBufferConfig *enable)
{
    return IaaApc_Init(working_buffer, init, enable);
}

int IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr, AudioEqConfig *eq, AudioHpfConfig *hpf, AudioVadConfig *vad,
                  AudioDereverbConfig *dereverb, AudioAgcConfig *agc)
{
    struct apc_object *apc    = check_handle(handle, "anr", __func__);
    int                result = 0;

    (void)vad;
    (void)dereverb;
    if (!apc)
        return -1;
    if (anr)
        result += apc_set_anr(apc, anr);
    if (eq)
        result += apc_set_eq(apc, eq);
    if (hpf)
        result += apc_set_hpf(apc, hpf);
    if (agc)
        result += apc_set_agc(apc, agc);
    return finish_config(result, "APC");
}

int IaaApc_GetConfig(APC_HANDLE handle, AudioProcessInit *init, AudioAnrConfig *anr, AudioEqConfig *eq,
                     AudioHpfConfig *hpf, AudioVadConfig *vad, AudioDereverbConfig *dereverb, AudioAgcConfig *agc)
{
    struct apc_object *apc = check_handle(handle, "anr", __func__);

    (void)vad;
    (void)dereverb;
    if (!apc)
        return -1;
    if (init)
        *init = apc->init;
    if (anr)
        *anr = apc->anr;
    if (eq)
        *eq = apc->eq;
    if (hpf)
        *hpf = apc->hpf;
    if (agc)
        *agc = apc->agc;
    return 0;
}

void IaaApc_Free(APC_HANDLE handle)
{
    release(handle, "anr", __func__);
}

int IaaApc_InitialFilterEnable(APC_HANDLE handle, int enable)
{
    struct apc_object *apc = handle;
    int                i;

    if (!apc)
    {
        ALGO_MSG("[%s]The ApcHandle is NULL\t", __func__);
        return -1;
    }
    if (!apc->noise)
        return -1;
    for (i = 0; i < APC_CHANNELS; i++)
        apc->noise->ns[i].initial_filter = enable;
    ALGO_MSG("[APC]Initial Filter %s!\t", enable ? "enable" : "disable");
    return 0;
}

int IaaApc_GetVadOut(APC_HANDLE handle)
{
    (void)handle;
    return 0;
}

void IaaApc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    *year = APC_VERSION_YEAR;
    *date = APC_VERSION_DATE;
    *time = APC_VERSION_TIME;
}

static int filter_all(struct apc_object *apc, short *samples)
{
    unsigned int channel;

    if (!apc || !samples)
        return -1;
    for (channel = 0; channel < apc->init.channel; channel++)
        apc_filter_channel(apc, channel, samples + channel);
    return 0;
}

unsigned int IaaAnr_GetBufferSize(void)
{
    return IaaApc_GetBufferSize(&only_anr);
}

ANR_HANDLE IaaAnr_Init(char *working_buffer, AudioAnrInit *init)
{
    return apc_start(working_buffer, init, &only_anr, "ANR", "audio_process_init");
}

ANR_HANDLE IaaAnr_Reset(char *working_buffer, AudioAnrInit *init)
{
    return apc_start(working_buffer, init, &only_anr, "ANR", "anr_init");
}

int IaaAnr_Config(ANR_HANDLE handle, AudioAnrConfig *anr)
{
    struct apc_object *apc = check_handle(handle, "anr", __func__);

    return apc && anr ? finish_config(apc_set_anr(apc, anr), "APC") : -1;
}

int IaaAnr_GetConfig(ANR_HANDLE handle, AudioAnrInit *init, AudioAnrConfig *anr)
{
    return check_handle(handle, "anr", __func__) ? IaaApc_GetConfig(handle, init, anr, 0, 0, 0, 0, 0) : -1;
}

int IaaAnr_Run(ANR_HANDLE handle, short *samples)
{
    return filter_all(apc_ready(handle, "AnrHandle", "AnrHandle", __func__), samples);
}

void IaaAnr_Free(ANR_HANDLE handle)
{
    release(handle, "anr", __func__);
}

unsigned int IaaEq_GetBufferSize(void)
{
    return IaaApc_GetBufferSize(&only_eq);
}

EQ_HANDLE IaaEq_Init(char *working_buffer, AudioEqInit *init)
{
    return apc_start(working_buffer, init, &only_eq, "EQ", "eq_init");
}

EQ_HANDLE IaaEq_Reset(char *working_buffer, AudioEqInit *init)
{
    return apc_start(working_buffer, init, &only_eq, "EQ", "eq_init");
}

int IaaEq_Config(EQ_HANDLE handle, AudioHpfConfig *hpf, AudioEqConfig *eq)
{
    struct apc_object *apc = check_handle(handle, "eq", __func__);

    if (!apc || !hpf || !eq)
        return -1;
    return finish_config(apc_set_eq(apc, eq) + apc_set_hpf(apc, hpf), "EQ");
}

int IaaEq_GetConfig(EQ_HANDLE handle, AudioEqInit *init, AudioHpfConfig *hpf, AudioEqConfig *eq)
{
    return check_handle(handle, "eq", __func__) ? IaaApc_GetConfig(handle, init, 0, eq, hpf, 0, 0, 0) : -1;
}

int IaaEq_Run(EQ_HANDLE handle, short *samples)
{
    return filter_all(apc_ready(handle, "AnrHandle", "ApcHandle", __func__), samples);
}

void IaaEq_Free(EQ_HANDLE handle)
{
    release(handle, "anr", __func__);
}

unsigned int IaaAgc_GetBufferSize(void)
{
    return IaaApc_GetBufferSize(&only_agc);
}

AGC_HANDLE IaaAgc_Init(char *working_buffer, AudioAgcInit *init)
{
    return apc_start(working_buffer, init, &only_agc, "AGC", "agc_init");
}

AGC_HANDLE IaaAgc_Reset(char *working_buffer, AudioAgcInit *init)
{
    return apc_start(working_buffer, init, &only_agc, "AGC", "agc_init");
}

int IaaAgc_Config(AGC_HANDLE handle, AudioAgcConfig *agc)
{
    struct apc_object *apc = check_handle(handle, "agc", __func__);

    return apc && agc ? finish_config(apc_set_agc(apc, agc), "APC") : -1;
}

int IaaAgc_GetConfig(AGC_HANDLE handle, AudioAgcInit *init, AudioAgcConfig *agc)
{
    return check_handle(handle, "agc", __func__) ? IaaApc_GetConfig(handle, init, 0, 0, 0, 0, 0, agc) : -1;
}

int IaaAgc_Run(AGC_HANDLE handle, short *samples)
{
    struct apc_object *apc = apc_ready(handle, "AnrHandle", "ApcHandle", __func__);
    int                i;

    if (!apc || !samples)
        return -1;
    apc_count_samples(apc);
    apc_level_channel(apc, 0, samples);
    for (i = 0; apc->init.channel == 2 && i < APC_POINTS; i++)
        samples[2 * i + 1] = samples[2 * i];
    return 0;
}

void IaaAgc_Free(AGC_HANDLE handle)
{
    release(handle, "agc", __func__);
}
