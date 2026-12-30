#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_modparam.h"
#include "mi_vdisp_modparam.h"
#include "mi_module_define.h"

MI_VDISP_ModParam_t g_stVdispModParam = {.vdisp_bufq_depth = 4};

#define VDISP_MODPARAM_GET(name, var) \
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VDISP", name, E_MI_MODPARAMTYPE_MI_U16, var)

static MI_S32 _MI_VDISP_MODPARAM_ParseJson(MI_VDISP_ModParam_t *pstModParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    VDISP_MODPARAM_GET("vdisp_bufq_depth", &pstModParam->vdisp_bufq_depth);
    VDISP_MODPARAM_GET("vdisp_outbuf_stride_h", &pstModParam->vdisp_outbuf_stride_h);
    VDISP_MODPARAM_GET("vdisp_outbuf_stride_v", &pstModParam->vdisp_outbuf_stride_v);

    return s32Ret;
}

static void _MI_VDISP_MODPARAM_Show(MI_VDISP_ModParam_t *pstModParam)
{
    DBG_KMSG(61, "\n---------- start dump VDISP modparam info ----------\n");
    DBG_KMSG(63, "%-25s :%d", "vdisp_bufq_depth", pstModParam->vdisp_bufq_depth);
    DBG_KMSG(64, "%-25s :%d", "vdisp_outbuf_stride_h", pstModParam->vdisp_outbuf_stride_h);
    DBG_KMSG(65, "%-25s :%d", "vdisp_outbuf_stride_v", pstModParam->vdisp_outbuf_stride_v);
    DBG_KMSG(67, "\n---------- end dump VDISP modparam info ------------\n");
}

MI_S32 MI_VDISP_MODPARAM_Init(void)
{
    MI_S32 s32Ret;

    s32Ret = _MI_VDISP_MODPARAM_ParseJson(&g_stVdispModParam);
    _MI_VDISP_MODPARAM_Show(&g_stVdispModParam);

    return s32Ret;
}

MI_S32 MI_VDISP_MODPARAM_Deinit(void)
{
    return MI_SUCCESS;
}
