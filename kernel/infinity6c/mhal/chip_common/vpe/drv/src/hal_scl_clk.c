#include "mi_common_datatype.h"
#include "../inc/hal_scl_clk.h"

HAL_SCL_Clk_Config_t g_stSclClkCfg;

HAL_SCL_Clk_Config_t *HAL_SCL_CLK_GetClkCfg(void)
{
    return &g_stSclClkCfg;
}
