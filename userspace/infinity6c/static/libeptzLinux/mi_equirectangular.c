#include "debug.h"
#include "eptz.h"

mi_eptz_err mi_erp_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_erp_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    eptz_data *pteptzData = (eptz_data *)apteptz_handle;
    ldc_bin_mi_cfg tldc_bin_mi_cfg;
    mi_eptz_err error_state;

    pteptzData->para.fc = aptmi_erp_para->fc;
    EPTZ_DBG("[DEBUG] deb_state: %d\n", 1037);
    error_state = eptz_lib_parameter_set(pteptzData, aptmi_erp_para);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 1038);
    error_state = eptz_lib_map_gen(pteptzData, &tldc_bin_mi_cfg, pldc_bin, aplbin_size);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 1039);

    return error_state;
}
