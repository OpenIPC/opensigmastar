#include <math.h>
#include <string.h>

#include "apc_internal.h"

#define EQ_DB_MAX     20
#define EQ_DB_MIN     (-50)
#define DB_PER_DOUBLE 6.644f
#define GAIN_ONE      256.0f
#define GAIN_MAX      2560
#define GAIN_MIN      1
#define NR_INTENSITY  20
#define NR_SMOOTHING  10
#define NR_PERIOD     2

static int start_noise(struct apc_object *apc)
{
    unsigned int i;

    for (i = 0; i < apc->init.channel; i++)
    {
        struct apc_ns *ns = &apc->noise->ns[i];

        ALGO_MSG("[NR] Converge mode: Normal\r");
        apc_ns_init(ns);
        apc_ns_set_intensity(ns, NR_INTENSITY);
        ns->smoothing  = NR_SMOOTHING;
        ns->period     = NR_PERIOD;
        ns->start_runs = apc->init.sample_rate / (2 * APC_POINTS);
    }
    return 0;
}

static int check_init(const AudioProcessInit *init, const char *name)
{
    if (init->point_number != APC_POINTS)
        ALGO_ERR("[%s] This %s Lib only support point_number = %d....\t", name, name, APC_POINTS);
    else if (init->channel < 1 || init->channel > APC_CHANNELS)
        ALGO_MSG("[%s] This %s Lib only support mono or stereo ....\r", name, name);
    else if (init->sample_rate != IAA_APC_SAMPLE_RATE_8000 && init->sample_rate != IAA_APC_SAMPLE_RATE_16000 &&
             init->sample_rate != IAA_APC_SAMPLE_RATE_48000)
        ALGO_MSG("[%s] This %s Lib only support sample rate 8K 16K 48K....\r", name, name);
    else
        return 0;
    return -1;
}

struct apc_object *apc_start(char *buffer, const AudioProcessInit *init, const AudioApcBufferConfig *enable,
                             const char *name, const char *init_name)
{
    struct apc_object *apc    = (struct apc_object *)buffer;
    char *             next   = (char *)(apc + 1);
    int                result = 0;
    unsigned int       i;

    if (!apc || !init || !enable)
    {
        ALGO_MSG("[%s] The workingBufferAddress or %s is NULL\t", name, init_name);
        return NULL;
    }
    ALGO_MSG("Checking IC....\r");
    if (!audio_check_ic())
    {
        ALGO_MSG("[%s] ****************** Warning!! IC version check wrong, disable %s Lib **********************",
                 name, name);
        return NULL;
    }
    ALGO_MSG("[%s] %s IC check pass. ver.%04x.%04x.%04x\r", name, name, APC_VERSION_YEAR, APC_VERSION_DATE,
             APC_VERSION_TIME);
    ALGO_MSG("[%s] FFT mode: floating point mode\r", name);
    memset(apc, 0, IaaApc_GetBufferSize((AudioApcBufferConfig *)enable));
    if (enable->anr_enable)
    {
        apc->noise = (struct apc_nr *)next;
        next += sizeof(struct apc_nr);
    }
    if (enable->eq_enable)
    {
        apc->filter = (struct apc_eq *)next;
        next += sizeof(struct apc_eq);
    }
    if (enable->agc_enable)
    {
        apc->leveller = (struct apc_leveller *)next;
        next += sizeof(struct apc_leveller);
    }
    apc->magic = APC_MAGIC;
    if (check_init(init, name))
        return NULL;
    apc->init = *init;
    ALGO_MSG("[%s] Point Number: %d\r", name, init->point_number);
    ALGO_MSG("[%s] Channel: %d\r", name, init->channel);
    ALGO_MSG("[%s] Sample rate: %d\r", name, init->sample_rate);
    apc->fft.tables = ne10_fft_init_r2c_float32(next, APC_WINDOW);

    if (apc->noise)
        result += start_noise(apc);
    for (i = 0; apc->leveller && i < APC_CHANNELS; i++)
        result += apc_level_init(&apc->leveller->level[i], init->sample_rate);
    if (result)
    {
        ALGO_MSG("[%s] %s internal initialize error\r", name, name);
        return NULL;
    }
    ALGO_MSG("[%s] %s internal initialize succeed\r", name, name);
    apc->initialised = 1;
    return apc;
}

static int check_anr(const AudioAnrConfig *anr)
{
    if (anr->anr_enable > 1)
        ALGO_MSG("[ANR] Error: Please ANR configuration the anr_enable 0 or 1!!");
    else if (anr->user_mode > 2)
        ALGO_MSG("[ANR] Error: Please ANR configuration the user_mode [0~2]!!");
    else if (!anr->anr_enable || !anr->user_mode)
        return 0;
    else if (anr->anr_intensity > 30)
        ALGO_MSG("[ANR] Error: Unsupported Intensity! [0~30]");
    else if (anr->anr_smooth_level > 10)
    {
        ALGO_MSG("[ANR] anr_smooth_level = %d", anr->anr_smooth_level);
        ALGO_MSG("[ANR] Error: Unsupported anr_smooth_level! [0~10]");
    }
    else if ((unsigned int)anr->anr_converge_speed > NR_SPEED_HIGH)
        ALGO_MSG("[ANR] Error: Unsupported anr_converge_speed! [0~2]");
    else
        return 0;
    return -1;
}

int apc_set_anr(struct apc_object *apc, const AudioAnrConfig *anr)
{
    int          result = 0;
    unsigned int i;

    apc->anr = *anr;
    for (i = 0; apc->noise && i < apc->init.channel; i++)
    {
        struct apc_ns *ns = &apc->noise->ns[i];

        result += check_anr(anr);
        if (!anr->user_mode)
        {
            apc_ns_set_intensity(ns, NR_INTENSITY);
            ns->smoothing = NR_SMOOTHING;
            ns->period    = NR_PERIOD;
            continue;
        }
        result += apc_ns_set_intensity(ns, anr->anr_intensity);
        ns->smoothing = anr->anr_smooth_level > 2 * APC_POINTS ? 2 * APC_POINTS : anr->anr_smooth_level;
        ns->period    = anr->anr_converge_speed == NR_SPEED_MID    ? 2
                        : anr->anr_converge_speed == NR_SPEED_HIGH ? 1
                                                                   : 3;
    }
    return result;
}

static float equalizer_gain(int db)
{
    if (db > EQ_DB_MAX)
    {
        ALGO_MSG("WARNING : EQ setting could not be bigger than 20dB %d", db);
        return GAIN_MAX;
    }
    if (db < EQ_DB_MIN)
    {
        ALGO_MSG("WARNING : EQ setting could not be smaller than -100dB %d", db);
        return GAIN_MIN;
    }
    return (int)((float)pow(2.0, (double)((float)db / DB_PER_DOUBLE)) * GAIN_ONE);
}

int apc_set_eq(struct apc_object *apc, const AudioEqConfig *eq)
{
    unsigned int i;

    apc->eq = *eq;
    if (!apc->filter || !eq->eq_enable || !eq->user_mode)
        return 0;
    if (eq->eq_enable > 1)
        ALGO_MSG("[APC] Error: Please Config the eq_enable 0 or 1!!");
    else if (eq->user_mode > 1)
        ALGO_MSG("[APC] Error: Please EQ Config the user_mode 0 or 1!!");
    for (i = 0; i < APC_BINS; i++)
        apc->filter->gain[i] = equalizer_gain(eq->eq_gain_db[i]);
    return 0;
}

int apc_set_hpf(struct apc_object *apc, const AudioHpfConfig *hpf)
{
    static const struct
    {
        uint8_t stop;
        uint8_t edge;
    } edges[2][AUDIO_HPF_FREQ_BUTT] = {{{3, 25}, {4, 25}, {5, 25}, {16, 25}}, {{1, 1}, {1, 0}, {2, 0}, {7, 0}}};

    int wide = apc->init.sample_rate == IAA_APC_SAMPLE_RATE_16000;
    int i, stop;

    apc->hpf = *hpf;
    if (!apc->filter || !hpf->hpf_enable || !hpf->user_mode)
        return 0;
    if (apc->init.sample_rate == IAA_APC_SAMPLE_RATE_48000)
    {
        ALGO_MSG("[HPF] Unsupported sample rate : %d\t", apc->init.sample_rate);
        return -1;
    }
    if ((unsigned int)hpf->cutoff_frequency >= AUDIO_HPF_FREQ_BUTT)
    {
        ALGO_MSG("[%s]HPF parameter error\t", "HPF_Config");
        return -1;
    }
    stop = edges[wide][hpf->cutoff_frequency].stop;
    for (i = 0; i < APC_BINS; i++)
        apc->filter->high_pass[i] = i < stop ? 0 : GAIN_ONE;
    apc->filter->high_pass[stop] = edges[wide][hpf->cutoff_frequency].edge;
    return 0;
}

int apc_set_agc(struct apc_object *apc, const AudioAgcConfig *agc)
{
    int          result = 0;
    unsigned int i;

    apc->agc = *agc;
    for (i = 0; apc->leveller && i < apc->init.channel; i++)
        result += apc_level_set(&apc->leveller->level[i], agc);
    return result;
}
