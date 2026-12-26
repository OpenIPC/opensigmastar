#ifndef __DH_INTERNAL_H__
#define __DH_INTERNAL_H__

#include "AudioDhProcess.h"
#include "audio_common.h"

#define DH_FRAME      128
#define DH_BINS       (DH_FRAME + 1)
#define DH_HISTORY    20
#define DH_SUPPRESSED (1.0f / 256.0f)

#define DH_LOG(name, text) ALGO_ERR("[DH] [%s] " text, name)

enum dh_event
{
    DH_EVENT_NONE,
    DH_EVENT_HOWLING,
    DH_EVENT_CLEAR,
};

struct dh_detector
{
    int     lowest_bin;
    int     max_howling_bins;
    int     howling_frames;
    int     clear_frames;
    int     frames_above;
    int     frames_below;
    int     howling;
    int     history_next;
    int     history_full;
    uint8_t history[DH_HISTORY][DH_BINS];
    float   gain[DH_BINS];
};

#pragma GCC visibility push(hidden)

ALGO_DH_RET   dh_check_config(const AudioDhConfig *config, int sample_rate);
void          dh_detector_config(struct dh_detector *detector, const AudioDhConfig *config, int sample_rate);
enum dh_event dh_detect(struct dh_detector *detector, const AudioDhConfig *config, const float *spectrum);
void          dh_suppress(const struct dh_detector *detector, float *spectrum);

#pragma GCC visibility pop

#endif
