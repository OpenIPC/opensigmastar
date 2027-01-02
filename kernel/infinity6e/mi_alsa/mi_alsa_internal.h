#ifndef _MI_ALSA_INTERNAL_H_
#define _MI_ALSA_INTERNAL_H_

#include <linux/timer.h>
#include <linux/types.h>
#include <sound/asound.h>
#include "cam_os_wrapper.h"
#include <sound/pcm.h>

struct mi_alsa_timer_ops;
struct timer_list;
struct snd_pcm_substream;
struct snd_pcm_hw_params;

typedef enum
{
    CAPTURE_DEV_ID_AMIC = 0,
    CAPTURE_DEV_ID_DMIC = 1,
    CAPTURE_DEV_ID_I2S_RX = 2,
    CAPTURE_DEV_ID_LINE_IN = 3,
    CAPTURE_DEV_ID_RX_AND_SRC = 4,
    CAPTURE_DEV_COUNT_MAX = 5,
    CAPTURE_DEV_ID_MAX = 4,
    PLAYBACK_DEV_ID_LINE_OUT = 5,
    PLAYBACK_DEV_ID_I2S_TX = 6,
    DEV_ID_END = 7,
    PLAYBACK_DEV_ID_MAX = 6,
    PLAYBACK_DEV_COUNT_MAX = 2,
    DEV_COUNT_MAX = 7,
} MI_ALSA_Ctl_DeviceId_e;

typedef struct
{
    char name[20];
    struct
    {
        long int min;
        long int max;
    } volume[7];
} MI_ALSA_VolumeInfo_t;

struct sstar_alsa_timer
{
    const struct mi_alsa_timer_ops *timer_ops;
    CamOsSpinlock_t camos_lock;
    struct timer_list timer;
    long unsigned int base_time;
    unsigned int fractional_position;
    unsigned int fractional_period_reset;
    unsigned int fracational_buff_size;
    unsigned int fracational_peri_size;
    unsigned int rate;
    int elapsed;
    struct snd_pcm_substream *substream;
};

struct mi_alsa_timer_ops
{
    void (*free)(struct snd_pcm_substream *);
    int (*create)(struct snd_pcm_substream *);
    int (*start)(struct snd_pcm_substream *);
    int (*stop)(struct snd_pcm_substream *);
    int (*prepare)(struct snd_pcm_substream *);
    snd_pcm_uframes_t (*pointer)(struct snd_pcm_substream *);
};

int MI_ALSA_Register(void);

int MI_ALSA_UnRegister(void);

int mi_alsa_device_open(int card_num, int dev_num, int dir);

int mi_alsa_device_close(int card_num, int dev_num, int dir);

int mi_alsa_device_start(int card_num, int dev_num, int dir);

int mi_alsa_device_stop(int card_num, int dev_num, int dir);

uint mi_alsa_device_pointer(int card_num, int dev_num, int dir, uint count);

int mi_alsa_device_prepare(int card_num, int dev_num, int dir);

s32 mi_alsa_device_hw_params(int card_num, int dev_num, int dir, struct snd_pcm_hw_params *hw_params);

int mi_alsa_capture(int card_num, int dev_num, void *from, u32 length);

int mi_alsa_playback(int card_num, int dev_num, void *to, u32 length);

int mi_alsa_device_resume(int card_num, int dev_num, int dir);

int mi_alsa_device_pause(int card_num, int dev_num, int dir);

int MI_ALSA_SetVolume(MI_ALSA_Ctl_DeviceId_e dev_id, long int value);

#endif
