#include "cam_os_wrapper.h"
#include "od_internal.h"

#ifdef CHIP_IFORD
#define CHIP_ID 0xfd
#else
#define CHIP_ID 0xac
#endif

int od_check_ic(void)
{
    if (CamOsChipId() == CHIP_ID)
        return 1;
    ALGO_ERR("Unexpected IC version");
    return 0;
}
