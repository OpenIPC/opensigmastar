#include <math.h>
#include <string.h>

#include "apc_internal.h"

#ifdef EQ_FLAT_START
#define EQ_GAIN_START  GAIN_ONE
#else
#define EQ_GAIN_START  4096.0f
#endif
#define EQ_BANDS       128
#define EQ_DB_MAX      20
#define EQ_DB_MIN      (-100)
#define DB_PER_DOUBLE  6.644f
#define GAIN_ONE       ((float)APC_WINDOW)
#define GAIN_STOP      (APC_WINDOW >> 8)
#define GAIN_MAX       (10 * APC_WINDOW)
#define HPF_EDGE_GAIN  (25 * GAIN_STOP)
#define VAD_THRESHOLD  (-30)
#define VAD_SPEECH     0.2f
#define NR_INTENSITY   20
#define NR_SMOOTHING   10

static APC_HANDLE refuse_handle(const char *name)
{
    ALGO_MSG("[%s]The ApcHandle is NULL\t", name);
    return NULL;
}

static int check_init(const AudioProcessInit *init)
{
    if (init->point_number != APC_POINTS)
        ALGO_ERR("[APC] This APC Lib only support point_number = %d....\t", APC_POINTS);
    else if (init->channel < 1 || init->channel > APC_CHANNELS)
        ALGO_MSG("[APC] This APC Lib only support mono or stereo ....\r");
    else if (init->sample_rate != IAA_APC_SAMPLE_RATE_8000 && init->sample_rate != IAA_APC_SAMPLE_RATE_16000 &&
             init->sample_rate != IAA_APC_SAMPLE_RATE_48000)
        ALGO_MSG("[APC] This APC Lib only support sample rate 8K 16K 48K....\r");
    else
        return 0;
    return -1;
}

#ifdef AGC_HISTORY
static int start_leveller(struct apc_leveller *leveller, const AudioProcessInit *apc)
{
    AudioAgcInit init = {APC_POINTS, apc->channel, 1};

    if (IaaAgc_Init((char *)leveller->agc, &init))
        return 0;
    ALGO_MSG("[AGC] Initialization Error\r");
    return -1;
}
#else
static int start_leveller(struct apc_leveller *leveller, const AudioProcessInit *apc)
{
    IAA_APC_SAMPLE_RATE rate = apc->sample_rate;
    AudioAgcInit init = {rate == IAA_APC_SAMPLE_RATE_8000 ? AGC_POINTS_MAX / 4 : AGC_POINTS_MAX, 1, 1};
    int          i;

    if (rate == IAA_APC_SAMPLE_RATE_16000)
        init.point_number = AGC_POINTS_MAX / 2;
    for (i = 0; i < APC_CHANNELS; i++)
        if (!IaaAgc_Init((char *)&leveller->agc[i], &init))
        {
            ALGO_MSG("[AGC] Initialization Error\r");
            return -1;
        }
    return 0;
}
#endif

static APC_HANDLE start(struct apc_object *apc, const AudioProcessInit *init, const AudioApcBufferConfig *enable)
{
    char *next = (char *)(apc + 1);
    int   i;

    memset(apc, 0, IaaApc_GetBufferSize((AudioApcBufferConfig *)enable));
    apc->magic  = APC_MAGIC;
    apc->init   = *init;
    apc->enable = *enable;
    if (enable->dr_enable == 1)
    {
        apc->dereverb = (float *)next;
        next += APC_CHANNELS * APC_WINDOW * sizeof(float);
    }
    if (enable->anr_enable == 1)
    {
        apc->nr = (struct apc_nr *)next;
        next += sizeof(struct apc_nr);
    }
    if (enable->eq_enable == 1)
    {
        apc->eq = (struct apc_eq *)next;
        next += sizeof(struct apc_eq);
    }
    if (enable->agc_enable == 1)
    {
        apc->leveller = (struct apc_leveller *)next;
        next += sizeof(struct apc_leveller);
    }
    ALGO_MSG("[APC] Point Number: %d\r", init->point_number);
    ALGO_MSG("[APC] Channel: %d\r", init->channel);
    ALGO_MSG("[APC] Sample rate: %d\r", init->sample_rate);
    apc->fft.tables = ne10_fft_init_r2c_float32(next, APC_WINDOW);

    if (apc->nr)
    {
#ifndef AGC_HISTORY
        ALGO_MSG("[NR] Converge mode: Normal\r");
#endif
        apc->nr->config.anr_intensity      = 2;
        apc->nr->config.anr_smooth_level   = NR_SMOOTHING;
        apc->nr->config.anr_converge_speed = NR_SPEED_MID;
        for (i = 0; i < APC_CHANNELS; i++)
        {
            apc_ns_init(&apc->nr->ns[i]);
            apc_ns_set_intensity(&apc->nr->ns[i], apc->nr->config.anr_intensity);
        }
    }
    if (apc->eq)
    {
        apc->eq->high_pass.cutoff_frequency = AUDIO_HPF_FREQ_150;
        for (i = 0; i < APC_BINS; i++)
            apc->eq->gain[i] = EQ_GAIN_START;
    }
    if (apc->leveller && start_leveller(apc->leveller, init))
    {
        ALGO_MSG("[APC] APC internal initialize error\r");
        return NULL;
    }
    ALGO_MSG("[APC] APC internal initialize succeed\r");
    apc->initialised = 1;
    return apc;
}

unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *enable)
{
    unsigned int size = sizeof(struct apc_object) + ne10_fft_size_r2c_float32(APC_WINDOW);

    if (enable->dr_enable)
        size += APC_CHANNELS * APC_WINDOW * sizeof(float);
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
    if (!working_buffer || !init || !enable)
    {
        ALGO_MSG("[APC] The workingBufferAddress or audio_process_init is NULL\t");
        return NULL;
    }
    ALGO_MSG("Checking IC....\r");
    if (!audio_check_ic())
    {
        ALGO_MSG("[APC] ****************** Warning!! IC version check wrong, disable APC Lib "
                 "**********************");
        return NULL;
    }
    ALGO_MSG("[APC] APC IC check pass. ver.%04x.%04x.%04x\r", APC_VERSION_YEAR, APC_VERSION_DATE, APC_VERSION_TIME);
    ALGO_MSG("[APC] FFT mode: floating point mode\r");
    memset(working_buffer, 0, IaaApc_GetBufferSize(enable));
    if (check_init(init))
        return NULL;
    return start((struct apc_object *)working_buffer, init, enable);
}

APC_HANDLE IaaApc_Reset(char *working_buffer, AudioProcessInit *init, AudioApcBufferConfig *enable)
{
    struct apc_object *apc = (struct apc_object *)working_buffer;

    if (!apc || !init || !enable)
    {
        ALGO_MSG("[APC] The workingBufferAddress or audio_process_init is NULL\t");
        return NULL;
    }
    if (!apc->initialised)
    {
        ALGO_ERR("[APC] Please run IaaAec_Init before run IaaApc_Reset\r");
        return NULL;
    }
    apc->initialised = 0;
    if (check_init(init))
        return NULL;
    ALGO_MSG("[APC] FFT mode: floating point mode\r");
#ifdef SIGMASTAR_BUGS
    if (start(apc, init, enable))
        apc->magic &= ~0xffu;
    return apc->initialised ? apc : NULL;
#else
    return start(apc, init, enable);
#endif
}

void IaaApc_Free(APC_HANDLE handle)
{
    struct apc_object *apc = handle;

    if (!apc)
    {
        refuse_handle(__func__);
        return;
    }
    apc->initialised = 0;
}

int IaaApc_GetConfig(APC_HANDLE handle, AudioProcessInit *init, AudioAnrConfig *anr, AudioEqConfig *eq,
                     AudioHpfConfig *hpf, AudioVadConfig *vad, AudioDereverbConfig *dereverb, AudioAgcConfig *agc)
{
    struct apc_object *apc = handle;

    (void)dereverb;
    if (init)
        *init = apc->init;
    if (anr)
    {
        if (apc->nr)
            *anr = apc->nr->config;
        else
            ALGO_MSG("[APC] NR buffer no init\r");
    }
    if (eq)
    {
        if (apc->eq)
            *eq = apc->eq->config;
        else
            ALGO_MSG("[APC] EQ buffer no init\r");
    }
    if (hpf)
    {
        if (apc->eq)
            *hpf = apc->eq->high_pass;
        else
            ALGO_MSG("[APC] HPF buffer no init\r");
    }
    if (vad)
    {
        if (apc->enable.vad_enable == 1)
            *vad = apc->vad;
        else
            ALGO_MSG("[APC] VAD buffer no init\r");
    }
    if (agc)
    {
        if (apc->leveller)
        {
            agc->agc_enable = apc->leveller->enable;
            agc->user_mode  = apc->leveller->user_mode;
            apc_agc_get(&apc->leveller->agc[0], agc);
        }
        else
            ALGO_MSG("[APC] AGC buffer no init\r");
    }
    return 0;
}

static int check_anr(const AudioAnrConfig *anr)
{
    if (anr->anr_enable > 1)
        ALGO_MSG("[APC] Error: Please ANR Config the anr_config 0 or 1!!");
    else if (anr->user_mode > 2)
        ALGO_MSG("[APC] Error: Please ANR Config the user_mode 0 or 1 or 2!!");
    else if (!anr->anr_enable || anr->user_mode != 1)
        return 0;
    else if (anr->anr_intensity > 30)
        ALGO_MSG("[APC] Error: Unsupported Intensity![0~30]");
    else if (anr->anr_smooth_level > 10)
        ALGO_MSG("[APC] Error: Unsupported anr_smooth_level![0~10]");
    else if ((unsigned int)anr->anr_converge_speed > NR_SPEED_HIGH)
        ALGO_MSG("[APC] Error: Unsupported anr_converge_speed![0~2]");
    else
        return 0;
    return -1;
}

static int check_eq(const AudioEqConfig *eq)
{
    if (eq->eq_enable > 1)
        ALGO_MSG("[APC] Error: Please Config the eq_enable 0 or 1!!");
    else if (eq->user_mode > 1)
        ALGO_MSG("[APC] Error: Please EQ Config the user_mode 0 or 1!!");
    else
        return 0;
    return -1;
}

static int check_hpf(const AudioHpfConfig *hpf)
{
    if (hpf->hpf_enable > 1)
        ALGO_MSG("[APC] Error: Please HPF Config the hpf_enable 0 or 1!!");
    else if (hpf->user_mode > 1)
        ALGO_MSG("[APC] Error: Please HPF Config the user_mode 0 or 1!!");
    else if (hpf->hpf_enable && hpf->user_mode && (unsigned int)hpf->cutoff_frequency >= AUDIO_HPF_FREQ_BUTT)
        ALGO_MSG("[APC] Error: Unsupported cutoff_frequency!!");
    else
        return 0;
    return -1;
}

static int check_vad(const AudioVadConfig *vad)
{
    if (vad->vad_enable > 1)
        ALGO_MSG("[APC] Error: Please VAD Config the vad_config 0 or 1!!");
    else if (vad->user_mode > 1)
        ALGO_MSG("[APC] Error: Please VAD Config the user_mode 0 or 1!!");
    else if (vad->vad_enable && vad->user_mode && vad->vad_threshold > 0)
        ALGO_MSG("[APC] Error: The vad_threshold is not support positive dbfs!!");
    else
        return 0;
    return -1;
}

static int check_agc(const AudioAgcConfig *agc)
{
    if (agc->agc_enable > 1)
        ALGO_MSG("[AGC] Error: Please AGCConfig the agc_enable 0 or 1!!");
    else if (agc->user_mode > 1)
        ALGO_MSG("[AGC] Error: Please AGC Config the user_mode 0 or 1!!");
    else if (agc->agc_enable && agc->user_mode && apc_agc_check(agc))
        return -1;
    else
        return 0;
    return -1;
}

static int set_anr(struct apc_nr *nr, const AudioAnrConfig *anr)
{
    int i;

    if (!nr)
        return anr->anr_enable ? -1 : 0;
    nr->config.anr_enable = anr->anr_enable;
    nr->config.user_mode  = anr->user_mode;
    if (!anr->anr_enable)
        return 0;
    nr->config.anr_intensity      = anr->user_mode ? anr->anr_intensity : NR_INTENSITY;
    nr->config.anr_smooth_level   = anr->user_mode ? anr->anr_smooth_level : NR_SMOOTHING;
    nr->config.anr_converge_speed = anr->user_mode ? anr->anr_converge_speed : NR_SPEED_MID;
    for (i = 0; i < APC_CHANNELS; i++)
    {
        apc_ns_set_intensity(&nr->ns[i], nr->config.anr_intensity);
        nr->ns[i].smoothing = nr->config.anr_smooth_level * 2;
        nr->ns[i].period    = nr->config.anr_converge_speed == NR_SPEED_MID    ? 2
                              : nr->config.anr_converge_speed == NR_SPEED_HIGH ? 1
                                                                               : 3;
    }
    return 0;
}

static int set_eq(struct apc_eq *eq, const AudioEqConfig *config)
{
    int i;

    if (!eq)
        return config->eq_enable ? -1 : 0;
    eq->config.eq_enable = config->eq_enable;
    eq->config.user_mode = config->user_mode;
#ifdef EQ_FLAT_START
    if (!config->user_mode)
        for (i = 0; i < APC_BINS; i++)
            eq->gain[i] = EQ_GAIN_START;
#endif
    if (!config->eq_enable || !config->user_mode)
        return 0;
    memcpy(eq->config.eq_gain_db, config->eq_gain_db, sizeof(eq->config.eq_gain_db));
    for (i = 0; i < APC_BINS; i++)
    {
        int     band = i * EQ_BANDS / APC_POINTS;
        int     warn = !i || band != (i - 1) * EQ_BANDS / APC_POINTS;
        int     db   = config->eq_gain_db[band];
        int16_t gain = (int16_t)(int)((float)pow(2.0, (double)((float)db / DB_PER_DOUBLE)) * GAIN_ONE);

        if (db > EQ_DB_MAX)
        {
            if (warn)
                ALGO_MSG("WARNING : EQ setting could not be bigger than 20dB %d", db);
            gain = GAIN_MAX;
        }
        if (db < EQ_DB_MIN)
        {
            if (warn)
                ALGO_MSG("WARNING : EQ setting could not be smaller than -100dB %d", db);
            gain = GAIN_STOP;
        }
        eq->gain[i] = gain;
    }
    eq->gain[APC_BINS - 1] = eq->gain[APC_BINS - 2];
    return 0;
}

static int set_hpf(struct apc_eq *eq, const AudioHpfConfig *config, IAA_APC_SAMPLE_RATE rate)
{
#if APC_POINTS == 256
    static const uint8_t stop_bins[2][AUDIO_HPF_FREQ_BUTT] = {{6, 7, 9}, {3, 5, 6}};
    static const uint8_t edge_bins[2][AUDIO_HPF_FREQ_BUTT] = {{1, 1, 1}, {1, 0, 0}};
#else
    static const uint8_t stop_bins[2][AUDIO_HPF_FREQ_BUTT] = {{3, 5, 6}, {2, 3, 4}};
    static const uint8_t edge_bins[2][AUDIO_HPF_FREQ_BUTT] = {{0}};
#endif

    IAA_HPF_FREQ cutoff = config->user_mode ? config->cutoff_frequency : AUDIO_HPF_FREQ_80;
    int          wide   = rate == IAA_APC_SAMPLE_RATE_16000;
    int          i;

    if (!eq)
        return config->hpf_enable ? -1 : 0;
    eq->high_pass.hpf_enable = config->hpf_enable;
    eq->high_pass.user_mode  = config->user_mode;
    if (!config->hpf_enable)
        return 0;
    eq->high_pass.cutoff_frequency = cutoff;
    if (rate != IAA_APC_SAMPLE_RATE_8000 && rate != IAA_APC_SAMPLE_RATE_16000)
    {
        ALGO_MSG("Unsupported sample rate : %d\t", rate);
        return -1;
    }
    for (i = 0; i < APC_BINS; i++)
        eq->high_pass_gain[i] = i < stop_bins[wide][cutoff] ? GAIN_STOP : GAIN_ONE;
    if (edge_bins[wide][cutoff])
        eq->high_pass_gain[stop_bins[wide][cutoff]] = HPF_EDGE_GAIN;
    return 0;
}

static int set_agc(struct apc_leveller *leveller, const AudioAgcConfig *agc, const AudioAnrConfig *anr)
{
    int i;

    if (!leveller)
        return agc->agc_enable ? -1 : 0;
    leveller->enable    = agc->agc_enable;
    leveller->user_mode = agc->user_mode;
    for (i = 0; agc->agc_enable && i < APC_CHANNELS; i++)
    {
        if (agc->user_mode)
            apc_agc_set(&leveller->agc[i], agc);
        else if (!anr || anr->user_mode == 2)
            apc_agc_set_default(&leveller->agc[i], anr != NULL);
    }
    return 0;
}

int IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr, AudioEqConfig *eq, AudioHpfConfig *hpf, AudioVadConfig *vad,
                  AudioDereverbConfig *dereverb, AudioAgcConfig *agc)
{
    struct apc_object *apc    = handle;
    int                result = 0;

    if ((anr && check_anr(anr)) || (eq && check_eq(eq)) || (hpf && check_hpf(hpf)) || (vad && check_vad(vad)))
        return -1;
    if (dereverb && dereverb->dereverb_enable > 1)
    {
        ALGO_MSG("[Dereverb] Error: Please DeReb Config the dereverb_enable");
        return -1;
    }
    if (agc && check_agc(agc))
        return -1;

    if (anr)
        result += set_anr(apc->nr, anr);
    if (eq)
        result += set_eq(apc->eq, eq);
    if (hpf)
        result += set_hpf(apc->eq, hpf, apc->init.sample_rate);
    if (vad)
    {
        apc->vad.vad_enable = vad->vad_enable;
        apc->vad.user_mode  = vad->user_mode;
        if (vad->vad_enable)
        {
            apc->vad.vad_threshold = vad->user_mode ? vad->vad_threshold : VAD_THRESHOLD;
            apc->vad_used          = 1;
        }
    }
    if (agc)
        result += set_agc(apc->leveller, agc, anr);
    if (!result)
        return 0;
    ALGO_MSG("[APC] Config Fail!!");
    return -1;
}

int IaaApc_SetDereverbMode(APC_HANDLE handle, int mode)
{
    struct apc_object *apc = handle;

    if (!apc)
    {
        refuse_handle(__func__);
        return -1;
    }
    apc->dereverb_mode = mode;
    return 0;
}

float *IaaApc_GetDereverbBuffer(APC_HANDLE handle)
{
    struct apc_object *apc = handle;

    return apc ? apc->dereverb : refuse_handle(__func__);
}

int IaaApc_GetDereverbHalfBufferSize(void)
{
    return APC_WINDOW;
}

float IaaApc_GetSpeechProb(APC_HANDLE handle)
{
    struct apc_object *apc = handle;

    if (!apc)
    {
        refuse_handle(__func__);
        return -1.0f;
    }
    return apc->nr ? apc->nr->ns[0].speech_prior : -1.0f;
}

int IaaApc_GetVadOut(APC_HANDLE handle)
{
    struct apc_object *apc = handle;

    if (!apc)
    {
        refuse_handle(__func__);
        return -1;
    }
    if (!apc->vad_used)
        return apc->enable.vad_enable == 1;
    return IaaApc_GetSpeechProb(apc) > VAD_SPEECH;
}

void IaaApc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    *year = APC_VERSION_YEAR;
    *date = APC_VERSION_DATE;
    *time = APC_VERSION_TIME;
}
