/* echo cancelling: interface */
#pragma GCC optimize("fp-contract=off")

#include <string.h>

#include "AudioAecProcess.h"
#include "aec.h"

#define AEC_VERSION_YEAR 0x2017
#define AEC_VERSION_DATE 0x0926
#define AEC_VERSION_TIME 0x0000

#define SAMPLE_RATE 16000
#define CLIP_LEVEL  0x7fbd
#define KEY_LENGTH  10
#define KEY_SHIFT   0x11
#define KEY_CODES   62

static struct aec_state *aec;
static char              license[KEY_LENGTH + 1];

static int have_state(void)
{
    if (!aec)
        ALGO_ERR("The AecWorkingBuff is NULL\t");
    return aec != NULL;
}

static int code_value(unsigned char code)
{
    if (code >= '0' && code <= '9')
        return code - '0';
    if (code >= 'A' && code <= 'Z')
        return code - 'A' + 10;
    if (code >= 'a' && code <= 'z')
        return code - 'a' + 36;
    return -1;
}

static char value_code(int value)
{
    if (value < 10)
        return value + '0';
    if (value < 36)
        return value - 10 + 'A';
    return value - 36 + 'a';
}

static char encode(char code)
{
    int value = code_value(code);

    if (value < 0)
    {
        ALGO_TEXT("The code is not permission...");
        return '*';
    }
    return value_code(value * 3 % KEY_CODES);
}

static char decode(char code)
{
    int value = code_value(code);
    int i;

    for (i = 0; (3 * i - value) % KEY_CODES; i++)
        ;
    return value_code(i);
}

int IaaAec_GetKeyLen(void)
{
    return KEY_LENGTH + 1;
}

int IaaAec_GetPointNum(void)
{
    return AEC_FRAME;
}

int IaaAec_GenKey(char *key)
{
    int i;

    for (i = 0; i < KEY_LENGTH; i++)
        key[i] = encode(license[i]);
    key[i] = 0;
    ALGO_ERR("%s", key);
    return 0;
}

int IaaAec_VerifyKey(char *key)
{
    int i;

    if (!have_state())
        return 0;
    memset(license, 0, sizeof(license));
    if (!audio_check_ic())
        return aec->supported;
    for (i = 0; i < KEY_LENGTH; i++)
        license[i] = decode(key[i]) - KEY_SHIFT;
    ALGO_ERR("%s", license);
    aec->supported |= 1;
    return aec->supported;
}

unsigned int IaaAec_GetBufferSize(void)
{
    ALGO_TEXT("[%s] Working buffer size = %d bytes\n", __func__, sizeof(struct aec_state));
    return sizeof(struct aec_state);
}

int IaaAec_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    *year = AEC_VERSION_YEAR;
    *date = AEC_VERSION_DATE;
    *time = AEC_VERSION_TIME;
    return 0;
}

static int start(const AudioAecProcessStruct *params)
{
    aec->points        = AEC_FRAME;
    aec->near_channels = params->nearend_channel;
    aec->far_channels  = params->farend_channel;
    aec->fft.points    = AEC_WINDOW;
    return aec_core_init(aec, SAMPLE_RATE);
}

int IaaAec_Init(char *workingBufferAddress, AudioAecProcessStruct *params)
{
    if (!workingBufferAddress || !params)
    {
        ALGO_ERR("The AecWorkingBuff or AudioAecProcessStruct is NULL\t");
        return -1;
    }
    aec = (struct aec_state *)workingBufferAddress;
    memset(aec, 0, sizeof(*aec));
    aec->supported = audio_check_ic();
    if (aec->supported)
        ALGO_TEXT("[AEC] AEC IC check pass. ver.%04x.%04x.%04x\r\n", AEC_VERSION_YEAR, AEC_VERSION_DATE, AEC_VERSION_TIME);
    ALGO_TEXT("[AEC] Point Number: %d\r\n", AEC_FRAME);
    if (start(params))
    {
        ALGO_TEXT("[AEC] Initialization Error at Line %d\r\n", __LINE__);
        return -1;
    }
    IaaAec_SetMode(0);
    printf("--------------------------------------------------------------------------------\n");
    printf("                                                                                \n");
    printf("                                   NEON ENABLE                                  \n");
    printf("                                                                                \n");
    printf("--------------------------------------------------------------------------------\n");
    aec->initialized = 1;
    return 0;
}

int IaaAec_Reset(char *workingBufferAddress, AudioAecProcessStruct *params)
{
    if (!workingBufferAddress || !params)
    {
        ALGO_ERR("The WorkingBuff or AudioAecProcessStruct is NULL\t");
        return -1;
    }
    aec = (struct aec_state *)workingBufferAddress;
    if (!aec->initialized)
    {
        ALGO_TEXT("[AEC] Please run IaaAec_Init before run IaaAec_Reset\r\n");
        return -1;
    }
    audio_fft_free(&aec->fft);
    aec->last_far  = 0;
    aec->last_near = 0;
    if (start(params))
    {
        ALGO_TEXT("[AEC] Initialization Error at Line %d\r\n", __LINE__);
        return -1;
    }
    IaaAec_SetMode(0);
    memset(aec->near, 0, sizeof(aec->near));
    memset(aec->far, 0, sizeof(aec->far));
    memset(aec->near_side, 0, sizeof(aec->near_side));
    aec->side_enabled = 0;
    aec->clipped_now  = 0;
    aec->clipped_last = 0;
    return 0;
}

int IaaAec_Free(void)
{
    if (!have_state())
        return -1;
    audio_fft_free(&aec->fft);
    aec->initialized = 0;
    aec->supported   = 0;
    return 0;
}

int IaaAec_SetMode(int mode)
{
    if (!have_state())
        return -1;
    if (aec_set_suppression(aec, mode))
    {
        ALGO_TEXT("[AEC] Set mode error\n.");
        return -1;
    }
    return 0;
}

int IaaAec_SetGenDRInputBufEn(int enable)
{
    if (!have_state())
        return -1;
    aec->side_enabled = enable;
    return 0;
}

/* buffer: two spectra of 512 values, near and difference of the near channels */
int IaaAec_SetDRInputBufAddress(int *buffer, int points)
{
    if (!have_state())
        return -1;
    if (points != AEC_WINDOW)
        return 1;
    aec->side_near = (float *)buffer;
    aec->side_far  = (float *)buffer + AEC_WINDOW;
    return 0;
}

static float take_frame(const short *samples, unsigned int channels, float *frame, float last)
{
    unsigned int i;

    memmove(frame, frame + AEC_FRAME, AEC_FRAME * sizeof(*frame));
    for (i = 0; i < AEC_FRAME; i++)
    {
        float  value = channels == 2 ? (samples[2 * i] + samples[2 * i + 1]) >> 1 : samples[i];
        double step  = audio_fused_double(value, -(double)last, 0.9);

        frame[AEC_FRAME + i] = (float)(value + step);
        last                 = value;
    }
    return last;
}

static int is_clipped(const short *samples, unsigned int count)
{
    unsigned int i;

    for (i = 0; i < count; i++)
        if (samples[i] >= CLIP_LEVEL || samples[i] <= -CLIP_LEVEL)
            return 1;
    return 0;
}

static short to_sample(float value)
{
    int sample = (int)value;

    return audio_clip(sample);
}

int IaaAec_Run(short *near, short *far)
{
    unsigned int channels, i;

    if (!have_state())
        return -1;
    if (!aec->initialized || !aec->supported)
    {
        ALGO_TEXT("[AEC] Platform/License check failed!!\r\n");
        return -1;
    }

    channels = aec->near_channels;
    if (aec->side_enabled == 1)
        memmove(aec->near_side, aec->near_side + AEC_FRAME, AEC_FRAME * sizeof(float));
    aec->last_near = take_frame(near, channels, aec->near, aec->last_near);
    if (aec->side_enabled == 1 && channels == 2)
        for (i = 0; i < AEC_FRAME; i++)
            aec->near_side[AEC_FRAME + i] = near[2 * i] - near[2 * i + 1];

    aec->clipped_now  = is_clipped(near, AEC_FRAME * channels);
    aec->clipped      = aec->clipped_now || aec->clipped_last == 1;
    aec->clipped_last = aec->clipped_now;

    aec->last_far = take_frame(far, aec->far_channels, aec->far, aec->last_far);
    aec_take_far(aec, aec->far);
    aec_process(aec, aec->near, aec->near_side, aec->clipped);
    for (i = 0; i < AEC_FRAME; i++)
        near[i * channels] = to_sample(aec->near[i]);
    if (channels > 1)
        for (i = 0; i < AEC_FRAME; i++)
            near[2 * i + 1] = near[2 * i];
    return 0;
}
