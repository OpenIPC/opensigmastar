#include <stdio.h>
#include "debug.h"
#include "eptz.h"
#include "mi_mode.h"

int mi_erp_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    int ret = MI_EPTZ_ERR_NONE;
    EPTZ_DEV_HANDLE eptz_handle2 = eptz_handle;
    ldc_bin_mi_cfg bin_cfg;

    ((float *)eptz_handle2)[1478] = aptmi_eptz_para->fc;
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1037);
    }
    ret = eptz_lib_parameter_set(eptz_handle2, aptmi_eptz_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1038);
    }
    ret = eptz_lib_map_gen(eptz_handle2, &bin_cfg, pldc_bin, aplbin_size);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1039);
    }
    return ret;
}
