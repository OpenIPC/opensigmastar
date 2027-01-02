#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_common_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_modparam.h"
#include "mi_ldc_debug.h"
#include "common/mi_common_modparam.h"
#include "include/iford/mi_eptz_linux.h"




MI_LDC_ModParam_t g_stModParam = {
    .au32CmdqBuffSize = {0x1030, 0x4000, 0x1960},
    .regionPath = "/customer/region_info.bin",
    .bCropBlendingArea = 1,
    .threadPriority = 70,
    .firmwarePath = "/config/stitch_fw/stitch_blending",
    .ldc_clock = 0x16e36000,
    .pDisDumpPath = "/tmp",
};

static MI_S32 _MI_LDC_MODPARAM_ParseJsonModparam(void)
{
    MI_U32 *pMVar1;
    MI_U32 MVar2;
    MI_LDC_ModParam_t *pMVar3;
    MI_U32 u32ItemNum;
    MI_U32 au32CmdqBuffSize[3];
    MI_BOOL bByPassMode[3];

    au32CmdqBuffSize[1] = 0;
    au32CmdqBuffSize[2] = 0;
    bByPassMode[0] = 0;
    bByPassMode[1] = 0;
    u32ItemNum = 0;
    bByPassMode[2] = 0;
    au32CmdqBuffSize[0] = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_LDC","au32CmdqBuffSize",2,3,au32CmdqBuffSize,&u32ItemNum);
    pMVar1 = g_stModParam.au32CmdqBuffSize;
    for (MVar2 = 0; MVar2 != u32ItemNum; MVar2 = MVar2 + 1)
    {
        *pMVar1 = au32CmdqBuffSize[MVar2];
        pMVar1 = pMVar1 + 1;
    }
    pMVar3 = &g_stModParam;
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_LDC","regionPath",0x80,g_stModParam.regionPath);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","bCropBlendingArea",8,&g_stModParam.bCropBlendingArea);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","threadPriority",2,&g_stModParam.threadPriority);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","bStitchGain2Ldc",8,&g_stModParam.bStitchGain2Ldc);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","ldc_clock",2,&g_stModParam.ldc_clock);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","bDisDumpExcpTask",8,&g_stModParam.bDisDumpExcpTask);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_LDC","pDisDumpPath",0x80,g_stModParam.pDisDumpPath);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","bPatternGenEn",8,&g_stModParam);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_LDC","bOverFrame",8,&g_stModParam.bOverFrame);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_LDC","bByPassMode",8,3,bByPassMode,&u32ItemNum);
    for (MVar2 = 0; pMVar3 = (MI_LDC_ModParam_t *)pMVar3->bByPassMode, MVar2 != u32ItemNum; MVar2 = MVar2 + 1)
        *(u32 *)pMVar3 = (u32)bByPassMode[MVar2];
    return 0;
}

static void _MI_LDC_MODPARAM_ShowModparam(void)
{
}

MI_S32 MI_LDC_MODPARAM_ModparamInit(void)
{
    _MI_LDC_MODPARAM_ParseJsonModparam();
    _MI_LDC_MODPARAM_ShowModparam();
    return 0;
}

MI_S32 MI_LDC_MODPARAM_ModparamDeinit(void)
{
    return 0;
}
