#include "mi_common_datatype.h"
#include "mi_ive_modparam.h"
#include "internal/kernel/mi_common_internal.h"
#include "common/mi_common_modparam.h"

MI_IVE_ModParam_t g_stMiIveModParam;

void MI_IVE_MODPARAM_Init(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_IVE","ive_clk",2,&g_stMiIveModParam);
}

void *MI_IVE_MODPARAM_GetHandle(void)
{
    return &g_stMiIveModParam;
}
