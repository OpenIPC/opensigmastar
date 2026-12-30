#include <linux/device.h>
#include <linux/fs.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/timer.h>
#include <sound/core.h>
#include <sound/control.h>
#include <sound/initval.h>
#include <sound/pcm.h>

#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_alsa_internal.h"

#define MI_ALSA_NAME "mi_alsa"
#define MI_ALSA_MINOR_COUNT 256
#define MI_ALSA_MAX_BUFFER_SIZE (64 * 1024)
#define MI_ALSA_CAP_RATES (SNDRV_PCM_RATE_8000 | SNDRV_PCM_RATE_16000 | SNDRV_PCM_RATE_32000 | SNDRV_PCM_RATE_48000)
#define MI_ALSA_CAP_INFO (SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_MMAP_VALID)
#define MI_ALSA_PLAY_INFO (MI_ALSA_CAP_INFO | SNDRV_PCM_INFO_RESUME | SNDRV_PCM_INFO_PAUSE)

struct MI_ALSA_Model_t
{
    const char *name;
    int (*pcop)(struct snd_pcm_runtime *);
    int (*ccop)(struct snd_pcm_runtime *);
    struct snd_pcm_hardware hw;
};

struct MI_ALSA_Info_s
{
    struct snd_card *card;
    struct snd_pcm *pcm_array[DEV_COUNT_MAX];
    struct MI_ALSA_Model_t *this_model;
    struct snd_pcm_hardware pcm_hardware;
    CamOsSpinlock_t mix_camos_lock;
    int save_volume[DEV_COUNT_MAX][1];
};

typedef struct MI_ALSA_Info_s MI_ALSA_Info_t;

static const MI_ALSA_VolumeInfo_t mi_alsa_audio_volume_info = {
    .name = "audio dev",
    .volume = {
        [CAPTURE_DEV_ID_AMIC] = {0, 21},
        [CAPTURE_DEV_ID_DMIC] = {0, 4},
        [CAPTURE_DEV_ID_I2S_RX] = {0, 0},
        [CAPTURE_DEV_ID_LINE_IN] = {0, 7},
        [CAPTURE_DEV_ID_RX_AND_SRC] = {0, 0},
        [PLAYBACK_DEV_ID_LINE_OUT] = {-60, 30},
        [PLAYBACK_DEV_ID_I2S_TX] = {-60, 30},
    },
};

struct snd_pcm_hardware mi_alsa_hw[DEV_COUNT_MAX] = {
    [CAPTURE_DEV_ID_AMIC] = {
        .info = MI_ALSA_CAP_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = MI_ALSA_CAP_RATES,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
    [CAPTURE_DEV_ID_DMIC] = {
        .info = MI_ALSA_CAP_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = MI_ALSA_CAP_RATES,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
    [CAPTURE_DEV_ID_I2S_RX] = {
        .info = MI_ALSA_CAP_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = MI_ALSA_CAP_RATES,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
    [CAPTURE_DEV_ID_LINE_IN] = {
        .info = MI_ALSA_CAP_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = MI_ALSA_CAP_RATES,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
    [CAPTURE_DEV_ID_RX_AND_SRC] = {
        .info = MI_ALSA_CAP_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = MI_ALSA_CAP_RATES,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
    [PLAYBACK_DEV_ID_LINE_OUT] = {
        .info = MI_ALSA_PLAY_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = SNDRV_PCM_RATE_8000_48000,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
    [PLAYBACK_DEV_ID_I2S_TX] = {
        .info = MI_ALSA_PLAY_INFO,
        .formats = SNDRV_PCM_FMTBIT_S16_LE,
        .rates = MI_ALSA_CAP_RATES,
        .rate_min = 8000,
        .rate_max = 48000,
        .channels_min = 1,
        .channels_max = 2,
        .buffer_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .period_bytes_min = 64,
        .period_bytes_max = MI_ALSA_MAX_BUFFER_SIZE,
        .periods_min = 1,
        .periods_max = 512,
        .fifo_size = 0,
    },
};

struct MI_ALSA_Model_t sigma_model = {
    .name = "sigma_model",
};

struct MI_ALSA_Model_t *alsa_models[] = {
    &sigma_model,
    NULL,
};

static void alsa_timer_rearm(struct sstar_alsa_timer *ss_timer)
{
    ss_timer->timer.expires = jiffies + (ss_timer->fractional_period_reset + ss_timer->rate - 1) / ss_timer->rate;
    add_timer(&ss_timer->timer);
}

static void alsa_timer_update(struct sstar_alsa_timer *ss_timer)
{
    unsigned long delta;

    delta = jiffies - ss_timer->base_time;
    if (!delta)
        return;
    ss_timer->base_time += delta;
    delta *= ss_timer->rate;
    ss_timer->fractional_position += delta;
    while (ss_timer->fractional_position >= ss_timer->fracational_buff_size)
        ss_timer->fractional_position -= ss_timer->fracational_buff_size;
    while (ss_timer->fractional_period_reset <= delta)
    {
        ss_timer->elapsed++;
        ss_timer->fractional_period_reset += ss_timer->fracational_peri_size;
    }
    ss_timer->fractional_period_reset -= delta;
}

static int mi_alsa_timer_start(struct snd_pcm_substream *substream)
{
    struct sstar_alsa_timer *ss_timer = substream->runtime->private_data;

    CamOsSpinLock(&ss_timer->camos_lock);
    ss_timer->base_time = jiffies;
    alsa_timer_rearm(ss_timer);
    CamOsSpinUnlock(&ss_timer->camos_lock);
    return 0;
}

static int mi_alsa_timer_stop(struct snd_pcm_substream *substream)
{
    struct sstar_alsa_timer *ss_timer = substream->runtime->private_data;

    CamOsSpinLock(&ss_timer->camos_lock);
    del_timer(&ss_timer->timer);
    CamOsSpinUnlock(&ss_timer->camos_lock);
    return 0;
}

static int mi_alsa_timer_prepare(struct snd_pcm_substream *substream)
{
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct sstar_alsa_timer *ss_timer = runtime->private_data;

    ss_timer->fractional_position = 0;
    ss_timer->rate = runtime->rate;
    ss_timer->fracational_buff_size = runtime->buffer_size * HZ;
    ss_timer->fracational_peri_size = runtime->period_size * HZ;
    ss_timer->fractional_period_reset = ss_timer->fracational_peri_size;
    ss_timer->elapsed = 0;
    return 0;
}

static void alsa_timer_callback(unsigned long data)
{
    struct sstar_alsa_timer *ss_timer = (struct sstar_alsa_timer *)data;
    int elapsed;

    CamOsSpinLockIrqSave(&ss_timer->camos_lock);
    alsa_timer_update(ss_timer);
    alsa_timer_rearm(ss_timer);
    elapsed = ss_timer->elapsed;
    ss_timer->elapsed = 0;
    CamOsSpinUnlockIrqRestore(&ss_timer->camos_lock);
    if (elapsed)
        snd_pcm_period_elapsed(ss_timer->substream);
}

static snd_pcm_uframes_t mi_alsa_timer_pointer(struct snd_pcm_substream *substream)
{
    struct sstar_alsa_timer *ss_timer = substream->runtime->private_data;
    snd_pcm_uframes_t pos;

    CamOsSpinLock(&ss_timer->camos_lock);
    alsa_timer_update(ss_timer);
    pos = ss_timer->fractional_position / HZ;
    CamOsSpinUnlock(&ss_timer->camos_lock);
    return pos;
}

static int mi_alsa_timer_create(struct snd_pcm_substream *substream)
{
    struct sstar_alsa_timer *ss_timer;

    ss_timer = kzalloc(sizeof(*ss_timer), GFP_KERNEL);
    if (!ss_timer)
        return -ENOMEM;
    substream->runtime->private_data = ss_timer;
    init_timer(&ss_timer->timer);
    ss_timer->timer.data = (unsigned long)ss_timer;
    ss_timer->timer.function = alsa_timer_callback;
    CamOsSpinInit(&ss_timer->camos_lock);
    ss_timer->substream = substream;
    return 0;
}

static void mi_alsa_timer_free(struct snd_pcm_substream *substream)
{
    kfree(substream->runtime->private_data);
}

static struct mi_alsa_timer_ops timer_ops = {
    .create = mi_alsa_timer_create,
    .free = mi_alsa_timer_free,
    .prepare = mi_alsa_timer_prepare,
    .start = mi_alsa_timer_start,
    .stop = mi_alsa_timer_stop,
    .pointer = mi_alsa_timer_pointer,
};

#define get_mi_alsa_timer_ops(substream) (*(const struct mi_alsa_timer_ops **)(substream)->runtime->private_data)

static int mi_alsa_pcm_trigger(struct snd_pcm_substream *substream, int cmd)
{
    struct snd_pcm *pcm = substream->pcm;
    struct snd_card *card = pcm->card;
    int s32Ret;

    printk(KERN_DEBUG "%s %d cmd %d\n", __func__, 651, cmd);
    switch (cmd)
    {
        case SNDRV_PCM_TRIGGER_RESUME:
            mi_alsa_device_resume(card->number, pcm->device, substream->stream);
        case SNDRV_PCM_TRIGGER_START:
            s32Ret = get_mi_alsa_timer_ops(substream)->start(substream);
            if (s32Ret < 0)
                return s32Ret;
            return mi_alsa_device_start(card->number, pcm->device, substream->stream);
        case SNDRV_PCM_TRIGGER_SUSPEND:
            mi_alsa_device_pause(card->number, pcm->device, substream->stream);
        case SNDRV_PCM_TRIGGER_STOP:
            s32Ret = get_mi_alsa_timer_ops(substream)->stop(substream);
            if (s32Ret < 0)
                return s32Ret;
            return mi_alsa_device_stop(card->number, pcm->device, substream->stream);
        default:
            return -EINVAL;
    }
    return 0;
}

static int mi_alsa_pcm_prepare(struct snd_pcm_substream *substream)
{
    struct snd_pcm *pcm;
    struct snd_card *card;
    int s32Ret;

    pcm = substream->pcm;
    BUG_ON(!pcm);
    card = pcm->card;
    BUG_ON(!card);
    s32Ret = get_mi_alsa_timer_ops(substream)->prepare(substream);
    if (s32Ret < 0)
    {
        printk(KERN_DEBUG "failed to prepare mi alsa timer.\n");
        return s32Ret;
    }
    s32Ret = mi_alsa_device_prepare(card->number, pcm->device, substream->stream);
    if (s32Ret < 0)
    {
        printk(KERN_DEBUG "%s card%d dev%d dir%d prepare Failed\n", __func__, card->number, pcm->device, substream->stream);
        return s32Ret;
    }
    return 0;
}

static snd_pcm_uframes_t mi_alsa_pcm_pointer(struct snd_pcm_substream *substream)
{
    struct snd_pcm *pcm = substream->pcm;
    struct snd_card *card = pcm->card;
    struct snd_pcm_runtime *runtime = substream->runtime;
    snd_pcm_uframes_t pos;
    unsigned int count;

    pos = get_mi_alsa_timer_ops(substream)->pointer(substream);
    count = mi_alsa_device_pointer(card->number, pcm->device, substream->stream, frames_to_bytes(runtime, runtime->period_size));
    return bytes_to_frames(runtime, count);
}

static int mi_alsa_pcm_hardware_params(struct snd_pcm_substream *substream, struct snd_pcm_hw_params *hw_params)
{
    struct snd_pcm *pcm;
    struct snd_card *card;

    pcm = substream->pcm;
    BUG_ON(!pcm);
    card = pcm->card;
    if (mi_alsa_device_hw_params(card->number, pcm->device, substream->stream, hw_params) < 0)
        printk(KERN_DEBUG "%s card%d dev%d dir%d hw params Failed\n", __func__, card->number, pcm->device, substream->stream);
    return snd_pcm_lib_malloc_pages(substream, params_buffer_bytes(hw_params));
}

static int mi_alsa_pcm_hardware_free(struct snd_pcm_substream *substream)
{
    printk(KERN_DEBUG "%s %d\n", __func__, 761);
    return snd_pcm_lib_free_pages(substream);
}

static int mi_alsa_pcm_open(struct snd_pcm_substream *substream)
{
    MI_ALSA_Info_t *pstInfo;
    struct MI_ALSA_Model_t *this_model;
    struct snd_pcm_runtime *runtime;
    struct snd_card *card;
    struct snd_pcm *pcm;
    const struct mi_alsa_timer_ops *ops;
    int err;

    runtime = substream->runtime;
    BUG_ON(!runtime);
    pcm = substream->pcm;
    BUG_ON(!pcm);
    card = pcm->card;
    BUG_ON(!card);
    pstInfo = pcm->private_data;
    BUG_ON(!pstInfo);
    this_model = pstInfo->this_model;
    BUG_ON(!this_model);
    ops = &timer_ops;
    printk(KERN_DEBUG "%s %d\n", __func__, 791);
    err = ops->create(substream);
    if (err < 0)
    {
        printk(KERN_DEBUG "failed to create mi alsa timer.\n");
        return err;
    }
    get_mi_alsa_timer_ops(substream) = ops;
    runtime->hw = mi_alsa_hw[pcm->device];
    if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK)
    {
        if (this_model->pcop)
            err = this_model->pcop(substream->runtime);
    }
    else
    {
        if (this_model->ccop)
            err = this_model->ccop(substream->runtime);
    }
    if (err < 0)
    {
        get_mi_alsa_timer_ops(substream)->free(substream);
        return err;
    }
    mi_alsa_device_open(card->number, pcm->device, substream->stream);
    return 0;
}

static int mi_alsa_pcm_close(struct snd_pcm_substream *substream)
{
    struct snd_pcm *pcm;
    struct snd_card *card;

    pcm = substream->pcm;
    BUG_ON(!pcm);
    card = pcm->card;
    BUG_ON(!card);
    printk(KERN_DEBUG "%s %d\n", __func__, 847);
    get_mi_alsa_timer_ops(substream)->free(substream);
    mi_alsa_device_close(card->number, pcm->device, substream->stream);
    return 0;
}

static int mi_alsa_pcm_copy(struct snd_pcm_substream *substream, int channel, snd_pcm_uframes_t pos, void *dst, snd_pcm_uframes_t count)
{
    struct snd_pcm *pcm = substream->pcm;
    struct snd_card *card = pcm->card;
    struct snd_pcm_runtime *runtime = substream->runtime;
    u32 bytes = frames_to_bytes(runtime, count);

    if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK)
    {
        if (mi_alsa_playback(card->number, pcm->device, dst, bytes) < 0)
            return -EFAULT;
    }
    else if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
    {
        if (mi_alsa_capture(card->number, pcm->device, dst, bytes) < 0)
            return -EFAULT;
    }
    return 0;
}

static struct snd_pcm_ops mi_alsa_pcm_ops = {
    .open = mi_alsa_pcm_open,
    .close = mi_alsa_pcm_close,
    .ioctl = snd_pcm_lib_ioctl,
    .hw_params = mi_alsa_pcm_hardware_params,
    .hw_free = mi_alsa_pcm_hardware_free,
    .prepare = mi_alsa_pcm_prepare,
    .trigger = mi_alsa_pcm_trigger,
    .pointer = mi_alsa_pcm_pointer,
    .copy = mi_alsa_pcm_copy,
};

static int MI_ALSA_NewPcm(struct snd_card *card, int device, int capture_substreams, int playback_substreams, void *private_data)
{
    MI_ALSA_Info_t *pstInfo = private_data;
    struct snd_pcm *pcm = NULL;
    int err;
    unsigned char u8PcmName[128] = {0};

    BUG_ON(!card);
    BUG_ON(!pstInfo);
    err = snd_pcm_new(card, "MI Alsa Pcm", device, playback_substreams, capture_substreams, &pcm);
    if (err < 0)
    {
        printk(KERN_DEBUG "failed to call snd_pcm_new.\n");
        return err;
    }
    pstInfo->pcm_array[device] = pcm;
    if (capture_substreams)
        snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_CAPTURE, &mi_alsa_pcm_ops);
    if (playback_substreams)
        snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_PLAYBACK, &mi_alsa_pcm_ops);
    pcm->private_data = pstInfo;
    pcm->info_flags = 0;
    if (capture_substreams && !playback_substreams)
        snprintf(u8PcmName, sizeof(u8PcmName), "MI Alsa Pcm capture device %d", device);
    else if (capture_substreams && playback_substreams)
        snprintf(u8PcmName, sizeof(u8PcmName), "MI Alsa Pcm capture/playback device %d", device);
    strcpy(pcm->name, u8PcmName);
    snd_pcm_lib_preallocate_pages_for_all(pcm, SNDRV_DMA_TYPE_CONTINUOUS, snd_dma_continuous_data(GFP_KERNEL), 0, MI_ALSA_MAX_BUFFER_SIZE);
    return 0;
}

static int MI_ALSA_GetVolumeInfo(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    int dev_id = kcontrol->private_value;

    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = mi_alsa_audio_volume_info.volume[dev_id].min;
    uinfo->value.integer.max = mi_alsa_audio_volume_info.volume[dev_id].max;
    return 0;
}

static int MI_ALSA_GetVolume(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    MI_ALSA_Info_t *pstInfo = snd_kcontrol_chip(kcontrol);
    int dev_id = kcontrol->private_value;

    BUG_ON(!pstInfo);
    CamOsSpinLockIrqSave(&pstInfo->mix_camos_lock);
    ucontrol->value.integer.value[0] = pstInfo->save_volume[dev_id][0];
    CamOsSpinUnlockIrqRestore(&pstInfo->mix_camos_lock);
    return 0;
}

static int MI_ALSA_PutVolume(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    MI_ALSA_Info_t *pstInfo = snd_kcontrol_chip(kcontrol);
    int change, dev_id = kcontrol->private_value;
    long value;

    BUG_ON(!pstInfo);
    if (dev_id == CAPTURE_DEV_ID_I2S_RX)
        return 0;
    value = ucontrol->value.integer.value[0];
    if (value < mi_alsa_audio_volume_info.volume[dev_id].min)
        value = mi_alsa_audio_volume_info.volume[dev_id].min;
    else if (value > mi_alsa_audio_volume_info.volume[dev_id].max)
        value = mi_alsa_audio_volume_info.volume[dev_id].max;
    CamOsSpinLockIrqSave(&pstInfo->mix_camos_lock);
    change = pstInfo->save_volume[dev_id][0] != value;
    CamOsSpinUnlockIrqRestore(&pstInfo->mix_camos_lock);
    if (change)
    {
        if (MI_ALSA_SetVolume(dev_id, value))
            return 0;
    }
    pstInfo->save_volume[dev_id][0] = value;
    return change;
}

#define MI_ALSA_CONTROL(xname, xdev)                                                              \
    {                                                                                             \
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,                                                      \
        .access = SNDRV_CTL_ELEM_ACCESS_READWRITE | SNDRV_CTL_ELEM_ACCESS_TLV_READ,               \
        .name = xname,                                                                            \
        .info = MI_ALSA_GetVolumeInfo,                                                            \
        .get = MI_ALSA_GetVolume,                                                                 \
        .put = MI_ALSA_PutVolume,                                                                 \
        .private_value = xdev,                                                                    \
    }

static struct snd_kcontrol_new mi_alsa_control_infos[] = {
    MI_ALSA_CONTROL("Capture  Volume Amic", CAPTURE_DEV_ID_AMIC),
    MI_ALSA_CONTROL("Capture  Volume Dmic", CAPTURE_DEV_ID_DMIC),
    MI_ALSA_CONTROL("Capture  Volume I2S_RX", CAPTURE_DEV_ID_I2S_RX),
    MI_ALSA_CONTROL("Capture  Volume Line In", CAPTURE_DEV_ID_LINE_IN),
    MI_ALSA_CONTROL("Capture  Volume I2s Rx + Src", CAPTURE_DEV_ID_RX_AND_SRC),
    MI_ALSA_CONTROL("Playback Volume Line Out", PLAYBACK_DEV_ID_LINE_OUT),
    MI_ALSA_CONTROL("Playback Volume I2S_TX", PLAYBACK_DEV_ID_I2S_TX),
};

static int MI_ALSA_NewControl(struct snd_card *card, void *private_data)
{
    MI_ALSA_Info_t *pstInfo;
    struct snd_kcontrol *kcontrol;
    unsigned int idx;
    int err;

    BUG_ON(!card);
    BUG_ON(!private_data);
    pstInfo = private_data;
    CamOsSpinInit(&pstInfo->mix_camos_lock);
    strcpy(card->mixername, "Mi Alsa Mixer");
    for (idx = 0; idx < ARRAY_SIZE(mi_alsa_control_infos); idx++)
    {
        kcontrol = snd_ctl_new1(&mi_alsa_control_infos[idx], pstInfo);
        if (!kcontrol)
        {
            printk(KERN_DEBUG "failed to call snd_ctl_new1.\n");
            return -1;
        }
        err = snd_ctl_add(card, kcontrol);
        if (err < 0)
        {
            printk(KERN_DEBUG "failed to call snd_ctl_add.\n");
            return err;
        }
    }
    return 0;
}

static int mi_alsa_probe(struct device *dev)
{
    MI_ALSA_Info_t *pstInfo;
    struct snd_card *card = NULL;
    struct MI_ALSA_Model_t *pstModel = &sigma_model;
    int idx, err, count_max, count_min;

    err = snd_card_new(dev, SNDRV_DEFAULT_IDX1, SNDRV_DEFAULT_STR1, THIS_MODULE, sizeof(MI_ALSA_Info_t), &card);
    if (err < 0)
    {
        printk(KERN_DEBUG "failed to call snd_card_new.\n");
        return err;
    }
    pstInfo = card->private_data;
    pstInfo->card = card;
    pstInfo->this_model = pstModel;
    count_min = min(CAPTURE_DEV_COUNT_MAX, PLAYBACK_DEV_COUNT_MAX);
    count_max = max(CAPTURE_DEV_COUNT_MAX, PLAYBACK_DEV_COUNT_MAX);
    for (idx = 0; idx < count_max; idx++)
    {
        if (idx < count_min)
        {
            err = MI_ALSA_NewPcm(card, idx, 1, 1, pstInfo);
            if (err < 0)
            {
                printk(KERN_DEBUG "[%d] failed to create pcm device.\n", 1152);
                goto __nodev;
            }
        }
        else
        {
            err = MI_ALSA_NewPcm(card, idx, 1, 0, pstInfo);
            if (err < 0)
            {
                printk(KERN_DEBUG "[%d] failed to create pcm device.\n", 1162);
                goto __nodev;
            }
        }
    }
    err = MI_ALSA_NewControl(card, pstInfo);
    if (err < 0)
    {
        printk(KERN_DEBUG "failed to create control device.\n");
        goto __nodev;
    }
    strcpy(card->driver, "MI Alsa");
    strcpy(card->shortname, "MI Alsa");
    sprintf(card->longname, "MI Alsa %i", 1);
    dev_set_drvdata(dev, card);
    err = snd_card_register(card);
    if (err == 0)
        return 0;
__nodev:
    snd_card_free(card);
    return err;
}

static int snd_alsa_remove(struct device *dev)
{
    struct snd_card *card = dev_get_drvdata(dev);

    snd_card_free(card);
    return 0;
}

static int majorNumber;
static struct device *sstarAlsaDevice;
static struct class *sstarAlsaClass;

static struct file_operations fops = {
};

int MI_ALSA_UnRegister(void)
{
    if (sstarAlsaDevice)
        snd_alsa_remove(sstarAlsaDevice);
    if (sstarAlsaDevice)
    {
        CamDeviceDestroy(sstarAlsaClass, MKDEV(majorNumber, 0));
        sstarAlsaDevice = NULL;
    }
    if (sstarAlsaClass)
    {
        CamClassDestroy(sstarAlsaClass);
        sstarAlsaClass = NULL;
    }
    unregister_chrdev(majorNumber, MI_ALSA_NAME);
    return 0;
}

int MI_ALSA_Register(void)
{
    int err;

    majorNumber = register_chrdev(0, MI_ALSA_NAME, &fops);
    if (majorNumber < 0)
        return majorNumber;
    sstarAlsaClass = CamClassCreate(THIS_MODULE, MI_ALSA_NAME);
    if (IS_ERR(sstarAlsaClass))
    {
        unregister_chrdev(majorNumber, MI_ALSA_NAME);
        printk(KERN_ALERT "[%d]Failed to register device class\n", 1243);
        return PTR_ERR(sstarAlsaClass);
    }
    sstarAlsaDevice = CamDeviceCreate(sstarAlsaClass, NULL, MKDEV(majorNumber, 0), NULL, MI_ALSA_NAME);
    if (IS_ERR(sstarAlsaDevice))
    {
        CamClassDestroy(sstarAlsaClass);
        unregister_chrdev(majorNumber, MI_ALSA_NAME);
        printk(KERN_ALERT "[%d]Failed to create the device\n", 1252);
        return PTR_ERR(sstarAlsaDevice);
    }
    err = mi_alsa_probe(sstarAlsaDevice);
    if (err < 0)
    {
        CamDeviceDestroy(sstarAlsaClass, MKDEV(majorNumber, 0));
        CamClassDestroy(sstarAlsaClass);
        unregister_chrdev(majorNumber, MI_ALSA_NAME);
        printk(KERN_ALERT "[%d]Failed to create the device\n", 1262);
        return err;
    }
    return 0;
}
