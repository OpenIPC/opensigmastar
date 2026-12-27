#include "cam_os_wrapper.h"
#include "md_internal.h"

#define CHIP_ID 0xac

int md_check_ic(void)
{
    if (CamOsChipId() == CHIP_ID)
        return 1;
    ALGO_ERR("Unexpected IC version");
    return 0;
}
