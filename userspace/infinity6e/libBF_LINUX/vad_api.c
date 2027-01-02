#include <stdlib.h>
#include <string.h>

#include "AudioVadProcess.h"
#include "bf_internal.h"
#include "vad_silk.h"

#define VAD_MAX_POINTS 256
#define VAD_MAX_VOTES  100

struct vad_object
{
    int             rate;
    unsigned int    channels;
    unsigned int    points;
    int16_t         mono[VAD_MAX_POINTS];
    unsigned int    vote_frames;
    unsigned int    votes;
    int             unused;
    int             threshold;
    int             vote[VAD_MAX_VOTES];
    struct silk_vad silk;
};

_Static_assert(sizeof(struct vad_object) == BF_VAD_WORDS * 4, "size of the VAD object");

unsigned int IaaVad_GetBufferSize(void)
{
    return sizeof(struct vad_object);
}

VAD_HANDLE IaaVad_Init(char *const working_buffer_address, VadInit *vad_init)
{
    struct vad_object *vad = (struct vad_object *)working_buffer_address;

    if (!vad || !vad_init)
    {
        ALGO_MSG("[VAD] The workingBufferAddress or vad_init is NULL\t");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        ALGO_MSG("[VAD] ****************** Warning!! IC version check wrong, disable VAD Lib **********************");
        return NULL;
    }
    ALGO_MSG("[VAD] VAD IC check pass. ver.%04x.%04x.%04x", BF_VERSION_YEAR, BF_VERSION_DATE, BF_VERSION_TIME);
    if (vad_init->point_number > VAD_MAX_POINTS)
    {
        ALGO_ERR("[VAD] This library only support up to %d point number!!", VAD_MAX_POINTS);
        return NULL;
    }
    memset(vad, 0, sizeof(*vad));
    vad->rate     = vad_init->sample_rate;
    vad->channels = vad_init->channel;
    vad->points   = vad_init->point_number;
    return vad;
}

int IaaVad_Config(VAD_HANDLE handle, VadConfig *vad_config)
{
    static const struct
    {
        const char *name;
        int         threshold;
    } sensitivity[] = {
        [VAD_SEN_LOW]  = {"Low", 5},
        [VAD_SEN_MID]  = {"Middle", 3},
        [VAD_SEN_HIGH] = {"High", 1},
    };
    struct vad_object *vad = handle;

    if (!vad)
    {
        ALGO_MSG("[%s]The VadHandle is NULL\t", __func__);
        return -1;
    }
    if ((unsigned int)vad_config->sensitivity > VAD_SEN_HIGH)
    {
        ALGO_MSG("[VAD] Sensitivity config setting ERROR....");
        ALGO_MSG("[%s]The Configuration setting ERROR\t", __func__);
        return -1;
    }
    if (vad_config->vote_frame < 1 || vad_config->vote_frame > VAD_MAX_VOTES)
    {
        ALGO_MSG("[%s]The Configuration setting ERROR\t", __func__);
        return -1;
    }
    vad->vote_frames = vad_config->vote_frame;
    printf("[VAD] Delay frame: %d\n", vad->vote_frames);
    vad->threshold = sensitivity[vad_config->sensitivity].threshold;
    printf("[VAD] Sensitivity: %s\n", sensitivity[vad_config->sensitivity].name);
    return 0;
}

int IaaVad_Run(VAD_HANDLE handle, short *pss_audio_in)
{
    struct vad_object *vad = handle;
    unsigned int       i;
    int                sum = 0;

    if (!vad)
    {
        ALGO_MSG("[%s]The VadHandle is NULL\t", __func__);
        return -1;
    }
    if (vad->channels == 1)
        memcpy(vad->mono, pss_audio_in, vad->points * sizeof(*vad->mono));
    else
        for (i = 0; i < vad->points; i++)
            vad->mono[i] = (pss_audio_in[2 * i] + pss_audio_in[2 * i + 1]) / 2;
    i            = vad->vote_frames ? vad->votes % vad->vote_frames : 0;
    vad->vote[i] = silk_vad_active_bands(&vad->silk, vad->mono) > 0;
    vad->votes   = i + 1;
    for (i = 0; i < VAD_MAX_VOTES; i++)
        sum += vad->vote[i];
    return vad->threshold < sum;
}

int IaaVad_Free(VAD_HANDLE handle)
{
    if (!handle)
    {
        ALGO_ERR(" [VAD]The handle is null!\t");
        return -1;
    }
    free(handle);
    return 0;
}
