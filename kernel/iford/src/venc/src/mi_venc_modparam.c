#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "common/mi_common_modparam.h"
#include "../hal_common/drv/pub/mi_venc_wrapper.h"
#include "../hal_common/drv/pub/mi_jpe_wrapper.h"
#include "../inc/mi_venc_modparam.h"

MI_VENC_ModuleParam_t g_stMiVencModParam = {
    .reencode_dqf = 8,
    .reencode_dqp = 4,
    .reencode_max_cnt = 4,
    .discard_dqf = 8,
    .discard_dqp = 4,
    .discard_max_cnt = 4,
    .frm_lost_win = 6,
    .use_ring_ref = 1,
    .max_jpe_task = 2,
    .jpeg_timeout_reset = 1,
    .thread_priority = 99,
    .max_chn_num = 8,
    .s32JpeHandShakeBlockEn = -1,
};

void MI_VENC_MODPARAM_Init(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","mi_timeout_reset",8,&g_stMiVencModParam.mi_timeout_reset);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","jpeg_timeout_reset",8,&g_stMiVencModParam.jpeg_timeout_reset);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","thread_priority",6,&g_stMiVencModParam.thread_priority);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","jpe_handshake_block_en",6, &g_stMiVencModParam.s32JpeHandShakeBlockEn);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","max_chn_num",6,&g_stMiVencModParam.max_chn_num) ;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","use_ring_ref",6,&g_stMiVencModParam.use_ring_ref);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","s32PreloadChnFlag",6,&g_stMiVencModParam.s32PreloadChnFlag);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","u32Chn0PreloadBufSize",2, &g_stMiVencModParam.u32Chn0PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","u32Chn1PreloadBufSize",2, &g_stMiVencModParam.u32Chn1PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","u32Chn2PreloadBufSize",2, &g_stMiVencModParam.u32Chn2PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","s32JpePreloadChnFlag",6,&g_stMiVencModParam.s32JpePreloadChnFlag );
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","u32JpeChn0PreloadBufSize",2, &g_stMiVencModParam.u32JpeChn0PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","u32JpeChn1PreloadBufSize",2, &g_stMiVencModParam.u32JpeChn1PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","u32JpeChn2PreloadBufSize",2, &g_stMiVencModParam.u32JpeChn2PreloadBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","ven_clock",2,&g_stMiVencModParam.u32VenClk);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","ven_clock_2nd",2,&g_stMiVencModParam.u32VenRiscClk);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","jpe_clock",2,&g_stMiVencModParam.u32JpeClk);
    MI_VENC_Wrapper_SetModParam();
    MI_JPE_Wrapper_SetModParam();
}

void *MI_VENC_MODPARAM_GetHandle(void)
{
    return &g_stMiVencModParam;
}
