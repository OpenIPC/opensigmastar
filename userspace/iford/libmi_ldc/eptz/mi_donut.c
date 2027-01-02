#include <stdio.h>
#include "debug.h"
#include "eptz.h"
#include "mi_mode.h"

int mi_donut_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    int ret = MI_EPTZ_ERR_NONE;
    EPTZ_DEV_HANDLE eptz_handle2 = eptz_handle;
    ldc_bin_mi_cfg bin_cfg;

    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1034);
    }
    ret = eptz_lib_parameter_set(eptz_handle2, aptmi_eptz_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1035);
    }
    ret = eptz_lib_map_gen(eptz_handle2, &bin_cfg, pldc_bin, aplbin_size);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1036);
    }
    return ret;
}
