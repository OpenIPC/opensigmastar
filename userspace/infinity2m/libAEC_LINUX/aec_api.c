#include <stdlib.h>
#include <string.h>

#include "aec_internal.h"

#define AEC_VERSION_YEAR 0x2019
#define AEC_VERSION_DATE 0x0513
#define AEC_VERSION_TIME 0x0000

#define AEC_CLIP_LEVEL 32700
#define AEC_KEY_LENGTH 11
#define AEC_KEY_BASE   62
#define AEC_KEY_FACTOR 3
#define AEC_KEY_SHIFT  17
#define AEC_MODE_MAX   25
#define AEC_BAND_MAX   126
#define AEC_DELAY_MAX  9
#define AEC_FAILURE    (-1)

/* AEC_KEY_FACTOR * AEC_KEY_INVERSE is 1 modulo AEC_KEY_BASE. */
#define AEC_KEY_INVERSE 21

static const char key_digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
static char       key[AEC_KEY_LENGTH];

_Static_assert(sizeof(struct aec_object) == 0x16bcc, "size of the AEC object");

static int key_digit(char c)
{
    const char *found = c ? strchr(key_digits, c) : NULL;

    return found ? found - key_digits : -1;
}

static int check_init(const AudioAecInit *init)
{
    if (init->point_number != AEC_FRAME)
    {
        ALGO_ERR("[AEC]This AEC Lib only support point_number = %d....", AEC_FRAME);
        return AEC_FAILURE;
    }
    if (init->nearend_channel < 1 || init->nearend_channel > AEC_CHANNELS)
    {
        ALGO_ERR("[AEC]The NearEnd Channel only support 1 or 2");
        return AEC_FAILURE;
    }
    if (init->farend_channel < 1 || init->farend_channel > AEC_CHANNELS)
    {
        ALGO_ERR("[AEC]The FarEnd Channel only support 1 or 2");
        return AEC_FAILURE;
    }
    if (init->sample_rate != IAA_AEC_SAMPLE_RATE_8000 && init->sample_rate != IAA_AEC_SAMPLE_RATE_16000)
    {
        ALGO_ERR("[AEC]The sample rate only support 16000 or 8000");
        return AEC_FAILURE;
    }
    return 0;
}

static void read_frame(float *frame, const int16_t *samples, unsigned int channels)
{
    int i;

    memcpy(frame, frame + AEC_FRAME, AEC_FRAME * sizeof(float));
    for (i = 0; i < AEC_FRAME; i++)
        frame[AEC_FRAME + i] = samples[i * channels];
}

static int is_clipped(const int16_t *samples, unsigned int count)
{
    unsigned int i;

    for (i = 0; i < count; i++)
        if (samples[i] > AEC_CLIP_LEVEL || samples[i] < -AEC_CLIP_LEVEL)
            return 1;
    return 0;
}

static void warn_saturation(const float *frame)
{
    int count = 0;
    int i;

    for (i = 0; i < AEC_FRAME - 1; i++)
        if (frame[i] == frame[i + 1] && (frame[i] == 32767.0f || frame[i] == -32768.0f))
            count++;
    if (count > AEC_FRAME / 3)
        ALGO_ERR("[AEC] The Microphone data is saturate\t");
}

static void start(struct aec_object *aec, const AudioAecInit *init, unsigned int sample_rate)
{
    static const uint32_t frequency[AEC_BANDS - 1] = {4, 6, 36, 49, 50, 51};
    static const uint32_t intensity[AEC_BANDS]     = {5, 4, 4, 5, 10, 10, 10};

    aec->point_number  = init->point_number;
    aec->near_channels = init->nearend_channel;
    aec->far_channels  = init->farend_channel;
    aec->near_frame[0] = aec->near[0];
    aec->near_frame[1] = aec->near[1];
    ALGO_MSG("[AEC]Setting: [%d][%d]", aec->point_number, AEC_BLOCKS);
    aec->fft.tables = (ne10_fft_r2c_cfg_float32_t)(aec + 1);
    aec->fft.points = AEC_WINDOW;
    aec_core_init(aec, sample_rate);
    aec->comfort_noise = 0;
    memcpy(aec->band_frequency, frequency, sizeof(frequency));
    memcpy(aec->band_intensity, intensity, sizeof(intensity));
    aec_mdf_init(aec);
}

unsigned int IaaAec_GetBufferSize(void)
{
    unsigned int size = sizeof(struct aec_object) + audio_fft_work_size(AEC_WINDOW);

    ALGO_MSG("[IaaAec_GetBufferSize]Working buffer size = %d bytes", size);
    return size;
}

AEC_HANDLE IaaAec_Init(char *working_buffer_address, AudioAecInit *aec_init)
{
    static const char  line[] = "--------------------------------------------------------------------------------";
    struct aec_object *aec = (struct aec_object *)working_buffer_address;

    if (!aec || !aec_init)
    {
        ALGO_ERR("The AecWorkingBuff or AudioAecProcessStruct is NULL");
        return NULL;
    }
    if (aec_init->sample_rate != 16000 && aec_init->sample_rate != 8000)
    {
        ALGO_ERR("The AudioAecProcessStruct is NULL");
        return NULL;
    }
    memset(aec, 0, sizeof(*aec));
    aec->supported = audio_check_ic();
    if (aec->supported)
        ALGO_MSG("[AEC]AEC IC check pass. ver.%04x.%04x.%04x", AEC_VERSION_YEAR, AEC_VERSION_DATE, AEC_VERSION_TIME);
    if (check_init(aec_init))
        return NULL;
    start(aec, aec_init, aec_init->sample_rate);
    ALGO_MSG("[AEC]Floating point mode.");
    printf("%s\n%*s\n%*s%*s\n%*s\n%s\n", line, 80, "", 46, "NEON ENABLE", 34, "", 80, "", line);
    aec->initialized = 1;
    return aec;
}

AEC_HANDLE IaaAec_Reset(char *working_buffer_address, AudioAecInit *aec_init)
{
    struct aec_object *aec = (struct aec_object *)working_buffer_address;

    if (!aec || !aec_init)
    {
        ALGO_ERR("The WorkingBuff or AudioAecProcessStruct is NULL");
        return NULL;
    }
    if (!aec->initialized)
    {
        ALGO_ERR("[AEC]Please run IaaAec_Init before run IaaAec_Reset");
        return NULL;
    }
    if (check_init(aec_init))
        return NULL;
    start(aec, aec_init, aec_init->sample_rate);
    memset(aec->near[0], 0, sizeof(aec->near[0]));
    memset(aec->far[0], 0, sizeof(aec->far[0]));
    aec->clipped      = 0;
    aec->clipped_last = 0;
    return aec;
}

int IaaAec_Config(AEC_HANDLE handle, AudioAecConfig *aec_config)
{
    struct aec_object *aec = handle;

    if (!aec || !aec_config)
    {
        ALGO_ERR("[AEC]The handle or aec_config is null!");
        return AEC_FAILURE;
    }
    if ((unsigned int)aec_config->comfort_noise_enable > IAA_AEC_TRUE)
    {
        ALGO_ERR("[AEC]Please Config the CngMode!");
        return AEC_FAILURE;
    }
    if (aec_config->suppression_mode_intensity[0] > AEC_MODE_MAX)
    {
        ALGO_ERR("[AEC]The SuppMode only support [0~25] for each element!");
        return AEC_FAILURE;
    }
    if (aec_config->suppression_mode_freq[0] < 1 || aec_config->suppression_mode_freq[0] > AEC_BAND_MAX)
    {
        ALGO_ERR("[AEC]The SuppMode_Band only support [1~126] for each element!");
        return AEC_FAILURE;
    }
    if (aec->near_channels == 2 && abs(aec_config->delay_sample) > AEC_DELAY_MAX)
    {
        ALGO_ERR("[AEC]The delay sample only support [-10~10] for each element!");
        return AEC_FAILURE;
    }
    aec->delay_sample  = aec_config->delay_sample;
    aec->comfort_noise = aec_config->comfort_noise_enable;
    if (aec_set_suppression(aec, aec_config->suppression_mode_intensity))
        ALGO_ERR("[AEC]Set mode error\n.");
    memcpy(aec->band_frequency, aec_config->suppression_mode_freq, sizeof(aec->band_frequency));
    return 0;
}

int IaaAec_Run(AEC_HANDLE handle, short *pss_aduio_near_end, short *pss_aduio_far_end)
{
    struct aec_object *aec = handle;
    int                i;

    if (!aec)
    {
        ALGO_ERR("The AecWorkingBuff is NULL");
        return AEC_FAILURE;
    }
    if (!aec->initialized || !aec->supported)
    {
        ALGO_ERR("[AEC]Platform/License check failed!!");
        return AEC_FAILURE;
    }
    if (aec->near_channels == 2)
    {
        /* The microphone that hears the echo first comes first */
        read_frame(aec->near[0], pss_aduio_near_end + (aec->delay_sample < 0), 2);
        read_frame(aec->near[1], pss_aduio_near_end + (aec->delay_sample >= 0), 2);
    }
    else
    {
        read_frame(aec->near[0], pss_aduio_near_end, 1);
    }
    aec->clipped      = is_clipped(pss_aduio_near_end, AEC_FRAME * aec->near_channels);
    aec->clipped_hold = aec->clipped_last == 1 ? 1 : aec->clipped;
    aec->clipped_last = aec->clipped;
    read_frame(aec->far[0], pss_aduio_far_end, aec->far_channels);
    warn_saturation(aec->near[0] + AEC_FRAME);
    aec_cancel_echo(aec);
    aec_suppress_residual(aec);
    for (i = 0; i < AEC_FRAME; i++)
        pss_aduio_near_end[i * aec->near_channels] = audio_to_sample(aec->near[0][i]);
    if (aec->near_channels == 2)
        for (i = 0; i < AEC_FRAME; i++)
            pss_aduio_near_end[2 * i + 1] = audio_to_sample(aec->near[1][i]);
    return 0;
}

int IaaAec_Free(AEC_HANDLE handle)
{
    struct aec_object *aec = handle;

    if (!aec)
    {
        ALGO_ERR("The AecWorkingBuff is NULL");
        return AEC_FAILURE;
    }
    audio_fft_free(&aec->fft);
    aec->initialized = 0;
    aec->supported   = 0;
    return 0;
}

void IaaAec_GetLibVersion(unsigned short *ver_year, unsigned short *ver_date, unsigned short *ver_time)
{
    *ver_year = AEC_VERSION_YEAR;
    *ver_date = AEC_VERSION_DATE;
    *ver_time = AEC_VERSION_TIME;
}

void IaaAec_GenKey(char *code_out)
{
    int i, digit;

    for (i = 0; i < AEC_KEY_LENGTH - 1; i++)
    {
        digit = key_digit(key[i]);
        if (digit < 0)
            ALGO_ERR("The code is not permission...");
        code_out[i] = digit < 0 ? '*' : key_digits[digit * AEC_KEY_FACTOR % AEC_KEY_BASE];
    }
    code_out[AEC_KEY_LENGTH - 1] = '\0';
}

/* A character that is no digit counts as the last digit, and so does the missing end of a short key. */
void IaaAec_VerifyKey(char *code_in)
{
    int i, digit;

    memset(key, 0, sizeof(key));
    if (!audio_check_ic())
        return;
    for (i = 0; i < AEC_KEY_LENGTH - 1; i++)
    {
        digit = key_digit(*code_in);
        if (digit < 0)
            digit = AEC_KEY_BASE - 1;
        key[i] = key_digits[digit * AEC_KEY_INVERSE % AEC_KEY_BASE] - AEC_KEY_SHIFT;
        if (*code_in)
            code_in++;
    }
}

int IaaAec_GetKeyLen(void)
{
    return AEC_KEY_LENGTH;
}
