#include <stdlib.h>
#include <string.h>

#include "AudioVadProcess.h"
#include "audio_common.h"
#include "vad_core.h"

#define VAD_BUFFER_SIZE 0x638
#define VAD_MAX_POINTS  480
#define VAD_LOG(text, ...) ALGO_ERR("[VAD] " text, ##__VA_ARGS__)

enum vad_mode
{
    VAD_MODE_GMM = 1,
    VAD_MODES    = 4,
};

struct vad_object
{
    int          rate;
    unsigned int channels;
    unsigned int points;
    unsigned int mode;
    unsigned int vote_frames;
    VadInstT     inst;
    int16_t      mono[VAD_MAX_POINTS];
};

_Static_assert(sizeof(struct vad_object) <= VAD_BUFFER_SIZE, "size of the VAD object");

unsigned int IaaVad_GetBufferSize(void)
{
    return VAD_BUFFER_SIZE;
}

VAD_HANDLE IaaVad_Init(char *const working_buffer_address, VadInit *vad_init)
{
    struct vad_object *vad = (struct vad_object *)working_buffer_address;

    if (!vad || !vad_init)
    {
        VAD_LOG("The workingBufferAddress or vad_init is NULL");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        VAD_LOG("Warning!! IC version check wrong, disable VAD Lib");
        return NULL;
    }
    ALGO_MSG("[VAD] VAD IC check pass. ver.%04x.%04x.%04x", 0x2023, 0x1003, 0x0000);
    memset(vad, 0, VAD_BUFFER_SIZE);
    vad->rate     = vad_init->sample_rate;
    vad->channels = vad_init->channel;
    vad->points   = vad_init->point_number;
    switch (vad->rate)
    {
        case IAA_VAD_SAMPLE_RATE_8000:
        case IAA_VAD_SAMPLE_RATE_16000:
        case IAA_VAD_SAMPLE_RATE_48000:
            break;
        default:
            VAD_LOG("Not support sample rate %d", vad->rate);
            VAD_LOG("Handle init ERROR!");
            return NULL;
    }
    if (vad->points > VAD_MAX_POINTS || WebRtcVad_InitCore(&vad->inst))
    {
        VAD_LOG("Handle init ERROR!");
        return NULL;
    }
    return vad;
}

int IaaVad_Config(VAD_HANDLE handle, VadConfig *vad_config)
{
    static const struct
    {
        const char *name;
        int         aggressiveness;
    } sensitivity[] = {
        [VAD_SEN_LOW]  = {"Low", 3},
        [VAD_SEN_MID]  = {"mid", 2},
        [VAD_SEN_HIGH] = {"high", 1},
    };
    struct vad_object *vad = handle;
    unsigned int       level;

    if (!vad || !vad_config)
    {
        ALGO_ERR("[%s]The %s is NULL", __func__, vad ? "VadConfig" : "VadHandle");
        return -1;
    }
    vad->vote_frames = vad_config->vote_frame;
    ALGO_MSG("[VAD] Delay frame: %d", vad->vote_frames);
    level = vad_config->sensitivity;
    if (level > VAD_SEN_HIGH)
    {
        VAD_LOG("Sensitivity config setting ERROR....");
        ALGO_ERR("[%s]The Configuration setting ERROR", __func__);
        return -1;
    }
    ALGO_MSG("[VAD] Sensitivity: %s", sensitivity[level].name);
    return WebRtcVad_set_mode_core(&vad->inst, sensitivity[level].aggressiveness);
}

int IaaVad_SetMode(VAD_HANDLE handle, int mode)
{
    struct vad_object *vad = handle;

    if (!vad)
    {
        VAD_LOG("The handle is Null!");
        return -1;
    }
    if ((unsigned int)mode >= VAD_MODES)
        return -1;
    if (vad->rate != IAA_VAD_SAMPLE_RATE_8000 && vad->rate != IAA_VAD_SAMPLE_RATE_16000)
    {
        VAD_LOG("[mode1] Not support sample rate %d", vad->rate);
        return -1;
    }
    vad->mode = mode;
    ALGO_MSG("[VAD] mode = %d", mode);
    return 0;
}

int IaaVad_Run(VAD_HANDLE handle, short *pss_audio_in)
{
    struct vad_object *vad = handle;
    const int16_t *    audio = pss_audio_in;
    unsigned int       i;
    int                active;

    if (!vad || !audio)
    {
        ALGO_ERR("[%s]The %s is NULL", __func__, vad ? "input pointer" : "VadHandle");
        return -1;
    }
    if (vad->mode != VAD_MODE_GMM)
    {
        VAD_LOG("This lib does not include mode %d", vad->mode);
        return 0;
    }
    if (vad->channels != 1)
    {
        for (i = 0; i < vad->points; i++)
            vad->mono[i] = (audio[2 * i] + audio[2 * i + 1]) / 2;
        audio = vad->mono;
    }
    if (vad->rate == IAA_VAD_SAMPLE_RATE_16000)
        active = WebRtcVad_CalcVad16khz(&vad->inst, audio, vad->points);
    else
        active = WebRtcVad_CalcVad8khz(&vad->inst, audio, vad->points / 2);
    return active > 0;
}

int IaaVad_Free(VAD_HANDLE handle)
{
    if (!handle)
    {
        VAD_LOG("The handle is Null!");
        return -1;
    }
    free(handle);
    return 0;
}
