#include "audio_common.h"
#include "audio_log.h"
#include "cam_os_wrapper.h"

#define IC_VERSION_IFLIEGEN 0xac

int audio_check_ic(void)
{
    static int checked, supported;

    audio_log_reload();
    if (!checked)
    {
        supported = CamOsChipId() == IC_VERSION_IFLIEGEN;
        if (!supported)
            ALGO_ERR("Unexpected IC version");
        checked = 1;
    }
    return supported;
}
