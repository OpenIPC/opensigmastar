#include <stdio.h>
#include "debug.h"
#include "eptz.h"
#include "mi_mode.h"

int mi_perspective_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    int ret = MI_EPTZ_ERR_NONE;
    EPTZ_DEV_HANDLE handle = eptz_handle;
    int *m33 = (int *)aptmi_eptz_para->m33;
    ldc_bin_mi_cfg bin_cfg;

    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[0]): %d\n", __FUNCTION__, 37, *m33);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[1]): %d\n", __FUNCTION__, 38, m33[1]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[2]): %d\n", __FUNCTION__, 39, m33[2]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[3]): %d\n", __FUNCTION__, 40, m33[3]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[4]): %d\n", __FUNCTION__, 41, m33[4]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[5]): %d\n", __FUNCTION__, 42, m33[5]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[6]): %d\n", __FUNCTION__, 43, m33[6]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[7]): %d\n", __FUNCTION__, 44, m33[7]);
    }
    if (DEB_MSG_LEVL & 4)
    {
        printf("[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[8]): %d\n", __FUNCTION__, 45, m33[8]);
    }
    ret = eptz_lib_parameter_set(handle, aptmi_eptz_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = eptz_lib_map_gen(handle, &bin_cfg, pldc_bin, aplbin_size);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
