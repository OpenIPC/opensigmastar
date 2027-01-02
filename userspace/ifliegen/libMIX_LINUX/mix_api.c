#include <math.h>
#include <string.h>

#include "AudioMixProcess.h"
#include "audio_common.h"
#ifdef CHIP_IFORD
#define MIX_BUFFER_SIZE     0x44c8
#define MIX_VERSION_YEAR    0x2024
#define MIX_VERSION_DATE    0x0327
#define MIX_MAX_STEP        20
#define MIX_FIRST_STEP      1
#define MIX_DUMP_IN         "Audio_MIX_input_data%d.pcm"
#else
#include "audio_json.h"

#define MIX_BUFFER_SIZE     0x451c
#define MIX_VERSION_YEAR    0x2025
#define MIX_VERSION_DATE    0x0704
#define MIX_MAX_STEP        10
#define MIX_FIRST_STEP      0
#define MIX_DUMP_IN         "Audio_MIX_input_data_ch%d.pcm"
#endif
#define MIX_MAGIC           0x30513057u
#define MIX_FRAME           128
#define MIX_WINDOW          (2 * MIX_FRAME)
#define MIX_BIT_WIDTH       16
#define MIX_SIDES           2
#define MIX_MAX_GAIN        80
#define MIX_LOG(name, text) ALGO_ERR("[MIX] [%s] Fail! " text, name)

struct mix_object
{
    unsigned int     magic;
    int              configured;
    AudioMixInit_t   init;
    AudioMixConfig_t config;
    float            step;
    float            channel_gain[MIX_MAX_CHN_NUM];
    float            limit[MIX_SIDES];
    float            history[MIX_MAX_CHN_NUM][MIX_WINDOW];
    float            scaled[MIX_WINDOW];
    float            sum[MIX_SIDES][MIX_WINDOW];
    float            overlap[MIX_SIDES][MIX_FRAME];
    int              dump;
    FILE *           dump_in[MIX_MAX_CHN_NUM];
    FILE *           dump_out;
};

_Static_assert(sizeof(struct mix_object) <= MIX_BUFFER_SIZE, "size of the MIX object");

unsigned int IaaMix_GetBufferSize(void)
{
    ALGO_MSG("[MIX] Working buffer size = %u bytes", MIX_BUFFER_SIZE);
    return MIX_BUFFER_SIZE;
}

static ALGO_MIX_RET check_init(const AudioMixInit_t *init, const char *name)
{
#ifndef CHIP_IFORD
    switch (init->sampleRate)
    {
        case 8000:
        case 16000:
        case 32000:
        case 48000:
            break;
        default:
            MIX_LOG(name, "Only support 8/16/32/48 KHz sample rate.");
            return ALGO_MIX_RET_INVALID_SAMPLERATE;
    }
#endif
    if (init->bitWidth != MIX_BIT_WIDTH)
    {
        MIX_LOG(name, "Only support 16 bitWidth.");
        return ALGO_MIX_RET_INVALID_BITWIDTH;
    }
    if (init->frameLength != MIX_FRAME)
    {
        MIX_LOG(name, "frameLength should be 128.");
        return ALGO_MIX_RET_INVALID_FRAMELENGTH;
    }
    if (init->inputNumber < 1 || init->inputNumber > MIX_MAX_CHN_NUM)
    {
        MIX_LOG(name, "The number of inputs should be 1 to 8.");
        return ALGO_MIX_RET_INVALID_CHN_NUM;
    }
    if (init->inputType != MIX_INPUT_MONO && init->inputType != MIX_INPUT_STEREO)
    {
        MIX_LOG(name, "Invalid input_type!");
        return ALGO_MIX_RET_INVALID_INPUT_TYPE;
    }
    if (init->inputNumber * init->inputType > MIX_MAX_CHN_NUM)
    {
        MIX_LOG(name, "The max channel number for stereo is 4!");
        return ALGO_MIX_RET_INVALID_CHN_NUM;
    }
    return ALGO_MIX_RET_SUCCESS;
}

#ifdef CHIP_IFORD
static int update_dump(struct mix_object *mix);
#endif

static MIX_HANDLE start(void *buffer, const AudioMixInit_t *init, const char *name)
{
    struct mix_object *mix = buffer;

    if (!mix || !init)
    {
        MIX_LOG(name, "The workBufAddress or init parameter is NULL!!");
        return NULL;
    }
    if (!audio_check_ic())
    {
        MIX_LOG(name, "Platform/License check failed!!");
        return NULL;
    }
    ALGO_MSG("[MIX] IC check pass");
    ALGO_MSG("[MIX] ver.%04x.%04x.%04x", MIX_VERSION_YEAR, MIX_VERSION_DATE, 0x0000);
    memset(mix, 0, MIX_BUFFER_SIZE);
    if (check_init(init, name))
        return NULL;
#ifdef CHIP_IFORD
    mix->config.stepSize = MIX_FIRST_STEP;
#endif
    mix->init     = *init;
    mix->step     = (float)(1 << MIX_FIRST_STEP);
    mix->limit[0] = 1.0f;
    mix->limit[1] = 1.0f;
#ifdef CHIP_IFORD
    if (update_dump(mix))
        return NULL;
#endif
    mix->magic    = MIX_MAGIC;
    return mix;
}

MIX_HANDLE IaaMix_Init(char *workBufAddress, AudioMixInit_t *mixInit)
{
    return start(workBufAddress, mixInit, "Init");
}

MIX_HANDLE IaaMix_Reset(char *workBufAddress, AudioMixInit_t *mixInit)
{
    return start(workBufAddress, mixInit, "Reset");
}

static ALGO_MIX_RET check_handle(const struct mix_object *mix, const char *name)
{
    if (!mix)
    {
        MIX_LOG(name, "The handle is NULL!!");
        return ALGO_MIX_RET_INVALID_HANDLE;
    }
    if (mix->magic != MIX_MAGIC)
    {
        MIX_LOG(name, "Please call IaaMix_Init first!");
        return ALGO_MIX_RET_INIT_ERROR;
    }
    return ALGO_MIX_RET_SUCCESS;
}

ALGO_MIX_RET IaaMix_SetConfig(MIX_HANDLE handle, AudioMixConfig_t *mixConfig)
{
    struct mix_object *mix = handle;
    ALGO_MIX_RET       ret;
    int                input;

    if (mix && !mixConfig)
    {
        MIX_LOG("SetConfig", "The Config is invalid!!");
        return ALGO_MIX_RET_INVALID_INPUT_POINTER;
    }
    ret = check_handle(mix, "SetConfig");
    if (ret)
        return ret;
    mix->configured = 0;
    for (input = 0; input < mix->init.inputNumber; input++)
    {
        if (mixConfig->chnGain[input] < -MIX_MAX_GAIN || mixConfig->chnGain[input] > MIX_MAX_GAIN)
        {
            ALGO_ERR("[MIX] [SetConfig] Fail! Channel %d, Invalid channel gain!", input);
            return ALGO_MIX_RET_INVALID_CHN_GAIN;
        }
        mix->config.chnGain[input] = mixConfig->chnGain[input];
        mix->channel_gain[input]   = (float)exp(mixConfig->chnGain[input] * 0.05 * M_LN10);
    }
    if (mixConfig->stepSize < 1 || mixConfig->stepSize > MIX_MAX_STEP)
    {
        MIX_LOG("SetConfig", "Invalid Step size!");
        return ALGO_MIX_RET_INVALID_STEPSIZE;
    }
    if (mixConfig->mode > MIX_DIRECT_ADD)
    {
        MIX_LOG("SetConfig", "Invalid mode!");
        return ALGO_MIX_RET_INVALID_MODE;
    }
    mix->config.stepSize = mixConfig->stepSize;
    mix->config.mode     = mixConfig->mode;
    mix->step            = (float)(1 << mixConfig->stepSize);
    mix->configured      = 1;
    return ALGO_MIX_RET_SUCCESS;
}

ALGO_MIX_RET IaaMix_GetConfig(MIX_HANDLE handle, AudioMixConfig_t *mixConfig)
{
    const struct mix_object *mix = handle;
    ALGO_MIX_RET             ret = check_handle(mix, "GetConfig");
    int                      input;

    if (ret)
        return ret;
    if (!mixConfig)
    {
        MIX_LOG("GetConfig", "The Config is invalid!!");
        return ALGO_MIX_RET_INVALID_INPUT_POINTER;
    }
#ifdef CHIP_IFORD
    /* rounds down, as SigmaStar's library does: 3 reads back as 2 */
    mixConfig->stepSize = (int)(log10((double)mix->step) * 3.321928094887362);
#else
    mixConfig->stepSize = mix->config.stepSize;
#endif
    mixConfig->mode     = mix->config.mode;
    ALGO_MSG("[MIX] sample_rate:%d bit_width:%d frame_length:%d inputNumber:%d inputType:%d", mix->init.sampleRate,
             mix->init.bitWidth, mix->init.frameLength, mix->init.inputNumber, mix->init.inputType);
    ALGO_MSG("[MIX] step_size:%d MIX_MODE:%d", mix->config.stepSize, mix->config.mode);
    for (input = 0; input < mix->init.inputNumber; input++)
    {
        mixConfig->chnGain[input] = mix->config.chnGain[input];
        ALGO_MSG("[MIX] chn_gain[%d]:%d", input, mix->config.chnGain[input]);
    }
    return ALGO_MIX_RET_SUCCESS;
}

static int close_dump(struct mix_object *mix)
{
    int input, failed = 0;

    for (input = 0; input < MIX_MAX_CHN_NUM; input++)
    {
        if (mix->dump_in[input] && fclose(mix->dump_in[input]))
            failed = 1;
        mix->dump_in[input] = NULL;
    }
    if (mix->dump_out && fclose(mix->dump_out))
        failed = 1;
    mix->dump_out = NULL;
    mix->dump     = 0;
    return failed ? -1 : 0;
}

static int open_dump(struct mix_object *mix)
{
    char directory[64], name[32];
    int  input;

    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    for (input = 0; input < mix->init.inputNumber; input++)
    {
        snprintf(name, sizeof(name), MIX_DUMP_IN, input);
        mix->dump_in[input] = audio_dump_open(directory, name, "wb");
        if (!mix->dump_in[input])
            return -1;
    }
    mix->dump_out = audio_dump_open(directory, "Audio_MIX_output_data.pcm", "wb");
    return mix->dump_out ? 0 : -1;
}

static int update_dump(struct mix_object *mix)
{
    int dump = audio_dump_level("AUDIO_MIX_DUMP") == 1;

    if (dump == mix->dump)
        return 0;
    if (!dump)
        return close_dump(mix);
    if (open_dump(mix))
    {
        close_dump(mix);
        return -1;
    }
    mix->dump = 1;
    return 0;
}

static int write_dump(const short *audio, size_t samples, FILE *file)
{
    return fwrite(audio, sizeof(*audio), samples, file) == samples ? 0 : -1;
}

static void read_input(struct mix_object *mix, const short *input)
{
    int sides    = mix->init.inputType;
    int channels = mix->init.inputNumber * sides;
    int channel, i;

    for (channel = 0; channel < channels; channel++)
    {
        const short *source = input + channel / sides * sides * MIX_FRAME + channel % sides;
        float *      frames = mix->history[channel];

        if (mix->config.mode == MIX_FRAME_TO_FRAME)
            memcpy(frames, frames + MIX_FRAME, MIX_FRAME * sizeof(float));
        for (i = 0; i < MIX_FRAME; i++)
            frames[MIX_FRAME + i] = source[i * sides];
    }
}

static void apply_window(float *samples)
{
    int i;

    for (i = 0; i < MIX_FRAME; i++)
    {
        samples[i] *= audio_window[i];
        samples[MIX_FRAME + i] *= audio_window[MIX_FRAME - i];
    }
}

static void add_inputs(struct mix_object *mix, int side, int count)
{
    int    sides = mix->init.inputType;
    float *sum   = mix->sum[side];
    int    input, i;

    memset(sum, 0, count * sizeof(float));
    for (input = 0; input < mix->init.inputNumber; input++)
    {
        memcpy(mix->scaled, mix->history[input * sides + side] + MIX_WINDOW - count, count * sizeof(float));
        audio_scale(mix->scaled, count, mix->channel_gain[input]);
        if (count == MIX_WINDOW)
            apply_window(mix->scaled);
        for (i = 0; i < count; i++)
            sum[i] += mix->scaled[i];
    }
}

static float limited_gain(float gain, float value)
{
#ifdef CHIP_IFORD
    if (value > 32767.0f)
        return 32767.0f / value;
    if (value < -32768.0f)
        return -32768.0f / value;
#else
    if (value > 32767.0f)
        return gain * (32767.0f / value);
    if (value < -32768.0f)
        return gain * (-32768.0f / value);
#endif
    return gain;
}

static float recovered_gain(const struct mix_object *mix, float gain)
{
    return gain < 1.0f ? gain + (1.0f - gain) / mix->step : gain;
}

static void mix_samples(struct mix_object *mix, int side, short *output)
{
    int   sides = mix->init.inputType;
    float gain  = mix->limit[side];
    int   i;

    add_inputs(mix, side, MIX_FRAME);
    for (i = 0; i < MIX_FRAME; i++)
    {
        float value = mix->sum[side][i] * gain;

        output[i * sides + side] = audio_to_sample(value);
        gain                     = recovered_gain(mix, limited_gain(gain, value));
    }
    mix->limit[side] = gain;
}

static void mix_frames(struct mix_object *mix, int side, short *output)
{
    int    sides   = mix->init.inputType;
    float *sum     = mix->sum[side];
    float *overlap = mix->overlap[side];
    float  peak    = 0.0f;
    float  gain;
    int    i;

    add_inputs(mix, side, MIX_WINDOW);
    for (i = 0; i < MIX_WINDOW; i++)
        if (fabsf(sum[i]) > fabsf(peak))
            peak = sum[i];
    gain = limited_gain(mix->limit[side], peak * mix->limit[side]);
#ifdef CHIP_IFORD
    /* the new gain counts from the next frame on and does not recover */
    audio_scale(sum, MIX_WINDOW, mix->limit[side]);
    mix->limit[side] = gain;
#else
    audio_scale(sum, MIX_WINDOW, gain);
    mix->limit[side] = recovered_gain(mix, gain);
#endif
    apply_window(sum);
    for (i = 0; i < MIX_FRAME; i++)
        output[i * sides + side] = audio_to_sample(overlap[i] + sum[i]);
    memcpy(overlap, sum + MIX_FRAME, MIX_FRAME * sizeof(float));
}

static void mix_directly(struct mix_object *mix, int side, short *output)
{
    int sides = mix->init.inputType;
    int i;

    add_inputs(mix, side, MIX_FRAME);
    for (i = 0; i < MIX_FRAME; i++)
        output[i * sides + side] = audio_to_sample(mix->sum[side][i]);
}

ALGO_MIX_RET IaaMix_Run(MIX_HANDLE handle, short *input, short *output)
{
    struct mix_object *mix = handle;
    ALGO_MIX_RET       ret;
    size_t             samples;
    int                index, side;

    if (mix && (!input || !output))
    {
        MIX_LOG("Run", "The input or output pointer is invalid!!");
        return ALGO_MIX_RET_INVALID_INPUT_POINTER;
    }
    ret = check_handle(mix, "Run");
    if (ret)
        return ret;
    if (!mix->configured)
    {
        MIX_LOG("Run", "Please call IaaMix_SetConfig first!");
        return ALGO_MIX_RET_INVALID_CALLING;
    }
    if (update_dump(mix))
    {
        MIX_LOG("Run", "Debug dump init error.");
        return ALGO_MIX_RET_INVALID_CALLING;
    }
    samples = MIX_FRAME * mix->init.inputType;
    for (index = 0; mix->dump && index < mix->init.inputNumber; index++)
        if (write_dump(input + index * samples, samples, mix->dump_in[index]))
        {
            MIX_LOG("Run", "Debug dump fwrite error.");
            return ALGO_MIX_RET_INVALID_CALLING;
        }
    read_input(mix, input);
    for (side = 0; side < (int)mix->init.inputType; side++)
    {
        switch (mix->config.mode)
        {
            case MIX_SAMPLE_TO_SAMPLE:
                mix_samples(mix, side, output);
                break;
            case MIX_FRAME_TO_FRAME:
                mix_frames(mix, side, output);
                break;
            default:
                mix_directly(mix, side, output);
                break;
        }
    }
    if (mix->dump && write_dump(output, samples, mix->dump_out))
    {
        MIX_LOG("Run", "Debug dump fwrite error.");
        return ALGO_MIX_RET_INVALID_CALLING;
    }
    return ALGO_MIX_RET_SUCCESS;
}

ALGO_MIX_RET IaaMix_Free(MIX_HANDLE handle)
{
    struct mix_object *mix = handle;
    ALGO_MIX_RET       ret = check_handle(mix, "Free");

    if (ret == ALGO_MIX_RET_INIT_ERROR)
        return ALGO_MIX_RET_SUCCESS;
    if (ret)
        return ret;
#ifdef CHIP_IFORD
    mix->magic = 0;
#endif
    return close_dump(mix) ? ALGO_MIX_RET_INVALID_CALLING : ALGO_MIX_RET_SUCCESS;
}

#ifndef CHIP_IFORD
unsigned int IaaMix_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("MIX", jsonfile);
}

static ALGO_MIX_RET read_json(void *target, char *buffer, const char *path, unsigned int size,
                              const struct audio_json_item *items, unsigned int count)
{
    if (!target || !buffer || !path)
    {
        ALGO_ERR("[MIX] The structure, the json buffer or the path of the json file is NULL.");
        return ALGO_MIX_RET_INVALID_INPUT_POINTER;
    }
    return audio_json_read("MIX", buffer, path, size, items, count) ? ALGO_MIX_RET_INVALID_JSONFILE
                                                                   : ALGO_MIX_RET_SUCCESS;
}

ALGO_MIX_RET IaaMix_InitReadFromJson(AudioMixInit_t *mixInit, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"mix_init_sampleRate", AUDIO_JSON_INT, &mixInit->sampleRate, 1},
        {"mix_init_bitWidth", AUDIO_JSON_INT, &mixInit->bitWidth, 1},
        {"mix_init_frameLength", AUDIO_JSON_INT, &mixInit->frameLength, 1},
        {"mix_init_inputNumber", AUDIO_JSON_INT, &mixInit->inputNumber, 1},
        {"mix_init_inputType", AUDIO_JSON_INT, &mixInit->inputType, 1},
    };

    return read_json(mixInit, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_MIX_RET IaaMix_ConfigReadFromJson(AudioMixConfig_t *mixConfig, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"mix_config_stepSize", AUDIO_JSON_INT, &mixConfig->stepSize, 1},
        {"mix_config_chnGain", AUDIO_JSON_INT, mixConfig->chnGain, MIX_MAX_CHN_NUM},
        {"mix_config_mode", AUDIO_JSON_INT, &mixConfig->mode, 1},
    };

    return read_json(mixConfig, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}
#endif
