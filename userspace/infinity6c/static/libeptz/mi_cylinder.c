#include "eptz.h"

mi_eptz_err mi_cylinder_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_cylinder_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    eptz_data *pteptzData = (eptz_data *)apteptz_handle;
    ldc_bin_mi_cfg tldc_bin_mi_cfg;
    mi_eptz_err error_state;

    if (aptmi_cylinder_para->fc < 1.0f)
    {
        aptmi_cylinder_para->fc = 1.0f;
    }
    else if (aptmi_cylinder_para->fc > 10.0f)
    {
        aptmi_cylinder_para->fc = 10.0f;
    }
    pteptzData->para.fc = aptmi_cylinder_para->fc;
    error_state = eptz_lib_parameter_set(pteptzData, aptmi_cylinder_para);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;

    error_state = eptz_lib_map_gen(pteptzData, &tldc_bin_mi_cfg, pldc_bin, aplbin_size);

    return error_state;
}
