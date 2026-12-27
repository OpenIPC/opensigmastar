#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_common_modparam.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_modparam.h"
#include "venc_macros.h"

MI_VENC_MODPARAM_Param_t g_stMiVencModParam = {
    .reencode_dqf           = 8,
    .reencode_dqp           = 4,
    .reencode_max_cnt       = 4,
    .discard_dqf            = 8,
    .discard_dqp            = 4,
    .discard_max_cnt        = 4,
    .use_ring_ref           = 1,
    .max_jpe_task           = 2,
    .mi_timeout_reset       = TRUE,
    .h26x_thread_priority   = 99,
    .jpe_thread_priority    = 98,
    .max_chn_num            = 9,
    .s32JpeHandShakeBlockEn = -1,
    .s32VenHandShakeBlockEn = -1,
    .u32YBuffRatio          = 93,
    .u32UvBuffRatio         = 50,
    .h26x_strict_task_seq   = TRUE,
    .fixed_realtime_fps     = TRUE,
    .s32VenWatchdogMode     = -1,
};

void MI_VENC_MODPARAM_Init(void)
{
    const char *              pModuleId   = "E_MI_MODULE_ID_VENC";
    MI_VENC_MODPARAM_Param_t *pstModParam = &g_stMiVencModParam;

    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "max_chn_num", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->max_chn_num);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "use_ring_ref", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->use_ring_ref);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "s32PreloadChnFlag", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->s32PreloadChnFlag);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32Chn0PreloadBufSize", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32Chn0PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32Chn1PreloadBufSize", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32Chn1PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32Chn2PreloadBufSize", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32Chn2PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "s32JpePreloadChnFlag", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->s32JpePreloadChnFlag);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32JpeChn0PreloadBufSize", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32JpeChn0PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32JpeChn1PreloadBufSize", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32JpeChn1PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32JpeChn2PreloadBufSize", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32JpeChn2PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "ven_clock", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32VenClk);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "ven_clock_2nd", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32VenRiscClk);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "jpe_clock", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32JpeClk);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "mi_timeout_reset", E_MI_MODPARAMTYPE_MI_BOOL, &pstModParam->mi_timeout_reset);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "h26x_thread_priority", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->h26x_thread_priority);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "jpe_thread_priority", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->jpe_thread_priority);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "jpe_handshake_block_en", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->s32JpeHandShakeBlockEn);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "ven_handshake_block_en", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->s32VenHandShakeBlockEn);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32YBuffRatio", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32YBuffRatio);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32UvBuffRatio", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32UvBuffRatio);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "use_bind_frc", E_MI_MODPARAMTYPE_MI_BOOL, &pstModParam->use_bind_frc);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "h26x_strict_task_seq", E_MI_MODPARAMTYPE_MI_BOOL, &pstModParam->h26x_strict_task_seq);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "fixed_realtime_fps", E_MI_MODPARAMTYPE_MI_BOOL, &pstModParam->fixed_realtime_fps);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "u32JpeIfbcChnBitMask", E_MI_MODPARAMTYPE_MI_U32, &pstModParam->u32JpeIfbcChnBitMask);
    MI_COMMON_MODPARAM_GETVALUE(pModuleId, "s32VenWatchdogMode", E_MI_MODPARAMTYPE_MI_S32, &pstModParam->s32VenWatchdogMode);
    MI_VENC_DRVCFG_ModParamInit();
}

void *MI_VENC_MODPARAM_GetHandle(void)
{
    return &g_stMiVencModParam;
}
