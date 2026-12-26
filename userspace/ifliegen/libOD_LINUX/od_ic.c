#include "cam_os_wrapper.h"
#include "od_internal.h"

#define CHIP_ID 0xac

int od_check_ic(void)
{
    if (CamOsChipId() == CHIP_ID)
        return 1;
    ALGO_ERR("Unexpected IC version");
    return 0;
}
