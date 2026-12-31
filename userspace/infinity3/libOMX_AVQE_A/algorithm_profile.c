/* state of the echo canceller, gain control and noise reduction below /proc/mstar */
#include <string.h>

#include "audio_common.h"

static const struct audio_profile_desc profile_desc = {
    "algorithm/AEC_NR_AGC",
    0x1000,
    {
        {PROFILE_STRING, "aec_init_status", 0x00},
        {PROFILE_UINT, "aec_work_buffer", 0x20},
        {PROFILE_UINT, "aec_point_number", 0x24},
        {PROFILE_UINT, "aec_mode", 0x28},
        {PROFILE_STRING, "agc_init_status", PROFILE_AGC_STATUS},
        {PROFILE_STRING, "agc_target_level", PROFILE_AGC_TARGET},
        {PROFILE_STRING, "agc_enable", PROFILE_AGC_ENABLE},
        {PROFILE_STRING, "apc_init_status", PROFILE_APC_STATUS},
        {PROFILE_UINT, "apc_work_buffer", PROFILE_APC_BUFFER},
        {PROFILE_UINT, "apc_point_number", PROFILE_APC_POINTS},
        {PROFILE_STRING, "apc_enable", PROFILE_APC_ENABLE},
        {PROFILE_UINT, "apc_mode", PROFILE_APC_MODE},
        {PROFILE_END},
    },
};

static struct audio_profile profile;
static int                  ready;

void algorithm_profile_open(void)
{
    if (!ready && audio_check_ic() && !audio_profile_create(&profile, &profile_desc))
        ready = 1;
}

void algorithm_profile_close(void)
{
    ready = 0;
    audio_profile_destroy(&profile, &profile_desc);
}

void algorithm_profile_number(int offset, unsigned int value)
{
    if (profile.map)
        memcpy((char *)profile.map + offset, &value, sizeof(value));
}

void algorithm_profile_text(int offset, const char *text)
{
    if (profile.map)
        strcpy((char *)profile.map + offset, text);
}
