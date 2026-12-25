#include "debug.h"
#include "eptz.h"

mi_eptz_err mi_perspective_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_projective_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    eptz_data *pteptzData = (eptz_data *)apteptz_handle;
    ldc_bin_mi_cfg tldc_bin_mi_cfg;
    mi_eptz_err error_state;
    const int *m33 = (const int *)aptmi_projective_para->m33;

    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[0]): %d\n", __func__, 34, m33[0]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[1]): %d\n", __func__, 35, m33[1]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[2]): %d\n", __func__, 36, m33[2]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[3]): %d\n", __func__, 37, m33[3]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[4]): %d\n", __func__, 38, m33[4]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[5]): %d\n", __func__, 39, m33[5]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[6]): %d\n", __func__, 40, m33[6]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[7]): %d\n", __func__, 41, m33[7]);
    EPTZ_PRINT(DEB_LEVEL_PARA, "[DEBUG] func: %s, line: %d, aptmi_projective_para->m33[8]): %d\n", __func__, 42, m33[8]);

    error_state = eptz_lib_parameter_set(pteptzData, aptmi_projective_para);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;

    error_state = eptz_lib_map_gen(pteptzData, &tldc_bin_mi_cfg, pldc_bin, aplbin_size);

    return error_state;
}
