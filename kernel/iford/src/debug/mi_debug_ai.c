#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "../ai/mi_ai_impl_datatype.h"
#include "hal_debug.h"

#define AI_DEV_NUM           9
#define AI_DPGA_GAIN_MIN     (-508)
#define AI_DPGA_GAIN_MAX     512

static MI_S32 _MI_AI_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetIfGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetDpgaGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_AUDIO_SampleRate_e _MI_AI_IMPL_GetDevSampleRateFromSinGenId(MI_U8 u8SinGenId);
static MI_S32 _MI_AI_DEBUG_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcDumpMiChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcDumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetDmicShareI2sClk(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

_MI_AI_ModRefOpsParam_t **g_pstAiModRefDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astAiDbgFsCmds[11] = {
    {.pu8Cmd = "set_inf_gain", .fpExecCmd = _MI_AI_DEBUG_ProcSetIfGain},
    {.pu8Cmd = "set_inf_mute", .fpExecCmd = _MI_AI_DEBUG_ProcSetIfMute},
    {.pu8Cmd = "set_dpga_gain", .fpExecCmd = _MI_AI_DEBUG_ProcSetDpgaGain},
    {.pu8Cmd = "set_dpga_mute", .fpExecCmd = _MI_AI_DEBUG_ProcSetDpgaMute},
    {.pu8Cmd = "singen", .fpExecCmd = _MI_AI_DEBUG_ProcSinGen},
    {.pu8Cmd = "dump_mi_chn", .fpExecCmd = _MI_AI_DEBUG_ProcDumpMiChn},
    {.pu8Cmd = "dump_mhal_chn", .fpExecCmd = _MI_AI_DEBUG_ProcDumpMhalChn},
    {.pu8Cmd = "set_i2s_dynamic_swap", .fpExecCmd = _MI_AI_DEBUG_ProcSetI2sDynamicSwap},
    {.pu8Cmd = "set_i2s_timing", .fpExecCmd = _MI_AI_DEBUG_ProcSetI2sTiming},
    {.pu8Cmd = "set_dmic_share_i2s_clk", .fpExecCmd = _MI_AI_DEBUG_ProcSetDmicShareI2sClk},
    {.pu8Cmd = "help", .fpExecCmd = _MI_AI_DEBUG_OnHelp},
};

static __always_inline MI_BOOL _MI_AI_IMPL_ProcIsOnString(const char *str)
{
    return DBG_STR_IS(str, "ON") || DBG_STR_IS(str, "on") || DBG_STR_IS(str, "1");
}

static __always_inline MI_BOOL _MI_AI_IMPL_ProcIsOffString(const char *str)
{
    return DBG_STR_IS(str, "OFF") || DBG_STR_IS(str, "off") || DBG_STR_IS(str, "0");
}

static MI_BOOL _MI_AI_IMPL_CheckSinGenId(MI_U8 u8SinGenId)
{
    return u8SinGenId == 0 || u8SinGenId == 10 || u8SinGenId == 11;
}

static MI_BOOL _MI_AI_IMPL_FindIf(MI_AI_If_e enAiIf, MI_AUDIO_DEV *const pDevId)
{
    MI_BOOL bFound = FALSE;
    MI_AUDIO_DEV AiDevId;
    MI_U8 i;

    for (AiDevId = 0; AiDevId < AI_DEV_NUM; AiDevId++)
    {
        for (i = 0; i < ARRAY_SIZE((*g_pstAiModRefDbgParam)->pDevImplStatus->aenAiIfs); i++)
        {
            if ((*g_pstAiModRefDbgParam)->pDevImplStatus[AiDevId].aenAiIfs[i] == enAiIf)
            {
                bFound = TRUE;
                *pDevId = AiDevId;
                break;
            }
        }
    }
    return bFound;
}

static MI_BOOL _MI_AI_IMPL_ProcDumpMhalChnCheckParam(MI_U8 argc, MI_U8 **argv)
{
    const char *enableDump;

    if (argc != 3)
    {
        return FALSE;
    }
    enableDump = (char *)argv[2];
    return _MI_AI_IMPL_ProcIsOnString(enableDump) || _MI_AI_IMPL_ProcIsOffString(enableDump);
}

static MI_BOOL _MI_AI_IMPL_ProcGetDumpEnable(const char *const enableDump)
{
    return _MI_AI_IMPL_ProcIsOnString(enableDump);
}

static MI_BOOL _MI_AI_IMPL_ProcDumpMiChnCheckParam(MI_U8 argc, MI_U8 **argv, const void *const pUsrData)
{
    const _MI_AI_DevImplStatus_t *pDevImplStatus = pUsrData;
    const char *enableDump;
    MI_U8 u8ChnGrpId;

    if (argc != 4)
    {
        return FALSE;
    }
    u8ChnGrpId = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (u8ChnGrpId >= pDevImplStatus->u8ChnGrpCnt)
    {
        return FALSE;
    }
    enableDump = (char *)argv[3];
    return _MI_AI_IMPL_ProcIsOnString(enableDump) || _MI_AI_IMPL_ProcIsOffString(enableDump);
}

static MI_S32 _MI_AI_DEBUG_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8SinGenId;
    MI_BOOL bEnable;
    MI_S32 s32Ret;

    if (argc == 3)
    {
        u8SinGenId = CamOsStrtoul((char *)argv[1], NULL, 10);
        bEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
        if (_MI_AI_IMPL_CheckSinGenId(u8SinGenId))
        {
            if (bEnable)
            {
                s32Ret = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSineGenStart(u8SinGenId, _MI_AI_IMPL_GetDevSampleRateFromSinGenId(u8SinGenId));
            }
            else
            {
                s32Ret = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSineGenStop(u8SinGenId);
            }
            if (s32Ret == MI_SUCCESS)
            {
                return MI_SUCCESS;
            }
        }
    }
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in singen.\n", u8DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_U8                   u8ChnGrp, u8ChnIdx, u8ChnCnt, u8Chn;
    MI_BOOL                 bMute;

    if (argc != 4)
    {
        goto illegal;
    }
    u8ChnGrp = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8ChnIdx = CamOsStrtoul((char *)argv[2], NULL, 10);
    bMute    = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (u8ChnGrp >= pstDev->u8ChnGrpCnt)
    {
        goto illegal;
    }
    u8ChnCnt = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(pstDev->stDevAttr.enSoundMode);
    if (u8ChnIdx >= u8ChnCnt || (pstDev->eDevStatus != E_MI_AI_STATUS_ATTACHED && pstDev->eDevStatus != E_MI_AI_STATUS_STARTED))
    {
        goto illegal;
    }
    DBG_INFO(877, "MhalDpgaMute u32DevId[%d] u8ChId[%d] bEnable[%d].\n", u8DevId, u8ChnGrp * u8ChnCnt + u8ChnIdx, bMute);
    u8Chn = u8ChnGrp * u8ChnCnt + u8ChnIdx;
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaMute(u8DevId, u8Chn, bMute) != MI_SUCCESS)
    {
        DBG_ERR(887, "Dev%d Chn%d MhalDpgaMute failed.\n", u8DevId, u8ChnGrp * u8ChnCnt + u8ChnIdx);
        handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga mute.\n", u8DevId, u8ChnGrp, u8ChnIdx);
        return MI_SUCCESS;
    }
    pstDev->astChnGrpImplStatus[u8ChnGrp].abMutes[u8ChnIdx] = bMute;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_mute.\n", u8DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
    MI_U8 u8If = 0;

    if (argc == 4)
    {
        u8If = CamOsStrtoul((char *)argv[1], NULL, 10);
    }
    if (u8If == E_MI_AI_IF_NONE || u8If >= E_MI_AI_IF_MAX)
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_inf_mute.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    bLeftMute = CamOsStrtoul((char *)argv[2], NULL, 10);
    bRightMute = CamOsStrtoul((char *)argv[3], NULL, 10);
    DBG_INFO(692, "MhalSetIfMute enAiIf[%d] s16LeftIfGain[%d] s16RightIfGain[%d].\n", u8If, bLeftMute, bRightMute);
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetIfMute(u8If, bLeftMute, bRightMute) != MI_SUCCESS)
    {
        DBG_ERR(702, "If[%d] MhalSetIfMute failed.\n", u8If);
        handle.OnPrintOut(handle, "MI AI device %d failed to set inf mute.\n", u8DevId);
        return MI_SUCCESS;
    }
    (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u8If].stMute.bLeftMute = bLeftMute;
    (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u8If].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_ProcSetDmicShareI2sClk(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = pUsrData;
    const char *helpStr;
    MI_BOOL bShareClk;

    if (argc == 2)
    {
        handle.OnPrintOut(handle, "bDmicShareI2sClk:%d\n", CamOsStrtoul((char *)argv[1], NULL, 10));
        helpStr = (char *)argv[1];
        if (DBG_STR_IS(helpStr, "help") || pDevImplStatus->eDevStatus != E_MI_AI_STATUS_OPENED)
        {
            DBG_BANNER(handle, '-', "-");
            handle.OnPrintOut(handle,
                              "OPPORTUNITY:(MI_AI_Open, MI_AI_AttachIf)\n"
                              "USAGE:echo set_dmic_share_i2s_clk [bShareClk] > /proc/mi_modules/mi_ai/mi_ai%d\n"
                              "[bShareClk] 0/1\n"
                              "EXAMPLE:echo set_dmic_share_i2s_clk 1 > /proc/mi_modules/mi_ai/mi_ai0\n",
                              u8DevId);
            DBG_BANNER(handle, '-', "-");
            return MI_SUCCESS;
        }
        if (DBG_STR_IS(helpStr, "1"))
        {
            bShareClk = CamOsStrtoul((char *)argv[1], NULL, 10);
            if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetDmicShareI2sClk(bShareClk) == MI_SUCCESS)
            {
                return MI_SUCCESS;
            }
            handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        }
    }
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dmic_share_i2s_clk.\n", u8DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AUDIO_I2sInfo_t *pI2sConfig;
    MI_AI_If_e enAiIf;
    char *optionStr;
    MI_S32 s32I2sIdx;
    char *ifStr;

    if (argc == 2 && DBG_STR_IS(argv[1], "help"))
    {
        DBG_BANNER(handle, '-', "-");
        handle.OnPrintOut(handle,
                          "OPPORTUNITY:(MI_AI_Open, MI_AI_SetI2SConfig)----After open AI device, before set I2S config.\n"
                          "USAGE:echo set_i2s_timing [If] [--pgm/--width/--inv_bck/--inv_wck/--short_ff_mode] [parameter] [enable] > /proc/mi_modules/mi_ai/mi_ai%d\n",
                          u8DevId);
        handle.OnPrintOut(handle,
                          "[If] I2S_A/I2S_B/I2S_C/I2S_D\n"
                          "[parameter] --pgm, 0/1; --width, u8_val; --inv_bck, 0/1; --inv_wck, 0/1; --short_ff_mode, 1/2/3\n"
                          "[enable] 0/1\n"
                          "EXAMPLE:echo set_i2s_timing I2S_A --inv_bck 1 1 > /proc/mi_modules/mi_ai/mi_ai0\n");
        DBG_BANNER(handle, '-', "-");
        return MI_SUCCESS;
    }
    if (argc != 5)
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_timing.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    ifStr = (char *)argv[1];
    optionStr = (char *)argv[2];
    handle.OnPrintOut(handle, "ifStr:%s|optionStr:%s|%d|%d\n", ifStr, optionStr, CamOsStrtoul((char *)argv[3], NULL, 10), CamOsStrtoul((char *)argv[4], NULL, 10));
    if (DBG_STR_IS(ifStr, "I2S_A"))
    {
        enAiIf = E_MI_AI_IF_I2S_A_01;
    }
    else if (DBG_STR_IS(ifStr, "I2S_B"))
    {
        enAiIf = E_MI_AI_IF_I2S_B_01;
    }
    else if (DBG_STR_IS(ifStr, "I2S_C"))
    {
        enAiIf = E_MI_AI_IF_I2S_C_01;
    }
    else if (DBG_STR_IS(ifStr, "I2S_D"))
    {
        enAiIf = E_MI_AI_IF_I2S_D_01;
    }
    else
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_timing.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if ((*(*g_pstAiModRefDbgParam)->pIfImplInfo)[enAiIf].eIfStatus != E_MI_AI_IF_STATUS_UNINIT)
    {
        handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_SetI2SConfig)----After open AI device, before set I2S config.\n");
        return MI_AI_ERR_BUSY;
    }
    s32I2sIdx = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->I2sIfToI2sSet(enAiIf);
    if (s32I2sIdx == -1)
    {
        DBG_ERR(1437, "MI AI device can not identify this interface[%d].\n", enAiIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pI2sConfig = &(*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[s32I2sIdx];
    if (DBG_STR_IS(optionStr, "--pgm"))
    {
        pI2sConfig->stInteCfg.bWsFmt = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else if (DBG_STR_IS(optionStr, "--width"))
    {
        pI2sConfig->stInteCfg.u8WsWidth = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else if (DBG_STR_IS(optionStr, "--inv_bck"))
    {
        pI2sConfig->stInteCfg.bBckInv = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else if (DBG_STR_IS(optionStr, "--inv_wck"))
    {
        pI2sConfig->stInteCfg.bWsInv = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else if (DBG_STR_IS(optionStr, "--short_ff_mode"))
    {
        pI2sConfig->stInteCfg.u8ShortFF = CamOsStrtoul((char *)argv[3], NULL, 10);
    }
    else
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_timing.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pI2sConfig->stInteCfg.bDetailNeed = CamOsStrtoul((char *)argv[4], NULL, 10);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_AI_If_e enAiIf;
    MI_BOOL bSwap02;
    MI_BOOL bSwap04;
    MI_BOOL bSwapLR;
    MI_BOOL bSwap08;
    char *ifStr;

    if (argc == 2 && DBG_STR_IS(argv[1], "help"))
    {
        DBG_BANNER(handle, '-', "-");
        handle.OnPrintOut(handle,
                          "OPPORTUNITY:(MI_AI_Open, MI_AI_Close)----After open AI device, before close AI device.\n"
                          "USAGE:echo set_i2s_dynamic_swap [If] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8] > /proc/mi_modules/mi_ai/mi_ai%d\n"
                          "[If] I2S_A/I2S_B/I2S_C/I2S_D\n"
                          "[bSwap_X_X] 0/1\n",
                          u8DevId);
        handle.OnPrintOut(handle, "EXAMPLE:echo set_i2s_dynamic_swap I2S_A 1 0 0 0 > /proc/mi_modules/mi_ai/mi_ai0\n");
        DBG_BANNER(handle, '-', "-");
        return MI_SUCCESS;
    }
    if (argc != 6)
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_dynamic_swap.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    ifStr = (char *)argv[1];
    bSwap02 = CamOsStrtoul((char *)argv[2], NULL, 10);
    bSwap04 = CamOsStrtoul((char *)argv[3], NULL, 10);
    bSwapLR = CamOsStrtoul((char *)argv[4], NULL, 10);
    bSwap08 = CamOsStrtoul((char *)argv[5], NULL, 10);
    handle.OnPrintOut(handle, "ifStr:%s|bSwap_0_2:%d|bSwap_0_4:%d|bSwap_L_R:%d|bSwap_0_8:%d\n", ifStr, bSwap02, bSwap04, bSwapLR, bSwap08);
    if (DBG_STR_IS(ifStr, "I2S_A"))
    {
        enAiIf = E_MI_AI_IF_I2S_A_01;
    }
    else if (DBG_STR_IS(ifStr, "I2S_B"))
    {
        enAiIf = E_MI_AI_IF_I2S_B_01;
    }
    else if (DBG_STR_IS(ifStr, "I2S_C"))
    {
        enAiIf = E_MI_AI_IF_I2S_C_01;
    }
    else if (DBG_STR_IS(ifStr, "I2S_D"))
    {
        enAiIf = E_MI_AI_IF_I2S_D_01;
    }
    else
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_dynamic_swap.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetI2sRxChSwap(enAiIf, bSwap02, bSwap04, bSwapLR, bSwap08) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 s32Ret;
    char *str;
    mi_sys_ModuleDevProcDbgFsCmd_t *pVal;
    int s32Val;
    MI_U8 *str1;

    pVal = g_astAiDbgFsCmds;
    s32Val = 0;
    do
    {
        if (pVal->fpExecCmd != NULL)
        {
            str = pVal->pu8Cmd;
            str1 = *argv;
            s32Ret = CamOsStrlen(str);
            s32Ret = CamOsStrncmp((char *)str1, str, s32Ret + 1);
            if (s32Ret == 0)
            {
                pVal->fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val++;
        pVal++;
    } while (s32Val != 11);
    DBG_ERR(1549, "no parsed cmd.\n");
    _MI_AI_DEBUG_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return 0;
}

static MI_S32 _MI_AI_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pstChnGrp;
    MI_U8 u8ChnCnt;
    MI_U8 i;
    MI_U8 j;

    u8ChnCnt = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(pstDev->stDevAttr.enSoundMode);
    for (i = 0; i < pstDev->u8ChnGrpCnt; i++)
    {
        pstChnGrp = &pstDev->astChnGrpImplStatus[i];
        DBG_BANNER(handle, '=', "Start AI ChnGrp%d info", i);
        handle.OnPrintOut(handle, "ChnGrpId  bEnable  ReadFrameCount  OutputPortBufSize\n");
        handle.OnPrintOut(handle, "%-8d  %-7d  %-14lld  %-17d\n", i, pstChnGrp->u8RefCnt != 0, pstChnGrp->u64ReadTotalFrmCnt, pstDev->u32ChnGrpBufSize);
        handle.OnPrintOut(handle, "Mute Status:\n");
        for (j = 0; j < u8ChnCnt; j++)
        {
            handle.OnPrintOut(handle, "Mute[%d]: %d\n", j, pstChnGrp->abMutes[j]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "Dpga Gain:\n");
        for (j = 0; j < u8ChnCnt; j++)
        {
            handle.OnPrintOut(handle, "Dpga Gain[%d]: %d\n", j, pstChnGrp->as16DpgaGain[j]);
        }
        DBG_BANNER(handle, '=', "End AI ChnGrp%d info", i);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_ProcDumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = pUsrData;
    MI_BOOL bEnableDump;
    char *dumpPath;

    if (!_MI_AI_IMPL_ProcDumpMhalChnCheckParam(argc, argv) || (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED))
    {
        goto ILLEGAL;
    }
    dumpPath = (char *)argv[1];
    bEnableDump = _MI_AI_IMPL_ProcGetDumpEnable((char *)argv[2]);
    CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
    if (bEnableDump == TRUE && pDevImplStatus->bDumpMhalChnEnable == FALSE)
    {
        if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->OpenAllDumpMhalChnFile(pDevImplStatus, dumpPath) != MI_SUCCESS)
        {
            goto ILLEGAL;
        }
        pDevImplStatus->bDumpMhalChnEnable = bEnableDump;
    }
    else if (bEnableDump == FALSE && pDevImplStatus->bDumpMhalChnEnable == TRUE)
    {
        (*g_pstAiModRefDbgParam)->pstAiProcfsOps->CloseAllDumpMhalChnFile(pDevImplStatus);
        pDevImplStatus->bDumpMhalChnEnable = bEnableDump;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
    return MI_SUCCESS;

ILLEGAL:
    CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mhal_chn.\n", u8DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_DEBUG_ProcDumpMiChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_BOOL bEnableDump;
    MI_U8 u8ChnGrpId;
    char *dumpPath;

    if (!_MI_AI_IMPL_ProcDumpMiChnCheckParam(argc, argv, pUsrData) || (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED))
    {
        goto ILLEGAL;
    }
    u8ChnGrpId = CamOsStrtoul((char *)argv[1], NULL, 10);
    dumpPath = (char *)argv[2];
    bEnableDump = _MI_AI_IMPL_ProcGetDumpEnable((char *)argv[3]);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];
    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (bEnableDump == TRUE && pChnGrpImplStatus->bDumpMiChnEnable == FALSE)
    {
        if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->OpenDumpMiChnFile(pDevImplStatus, u8ChnGrpId, dumpPath) != MI_SUCCESS)
        {
            goto ILLEGAL;
        }
        pChnGrpImplStatus->bDumpMiChnEnable = bEnableDump;
    }
    else if (bEnableDump == FALSE && pChnGrpImplStatus->bDumpMiChnEnable == TRUE)
    {
        (*g_pstAiModRefDbgParam)->pstAiProcfsOps->CloseDumpMiChnFile(pDevImplStatus, u8ChnGrpId);
        pChnGrpImplStatus->bDumpMiChnEnable = bEnableDump;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
    return MI_SUCCESS;

ILLEGAL:
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mi_chn.\n", u8DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_BOOL _MI_AI_IMPL_ProcSetDpgaGainCheckParam(MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = pUsrData;
    MI_U8 u8PhyChnCntPerChnGrp;
    MI_U8 u8ChnGrpId;
    MI_U8 u8PhyChnId;
    MI_S16 s16DpgaGain;

    if (argc != 4)
    {
        return FALSE;
    }
    u8ChnGrpId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8PhyChnId = CamOsStrtoul((char *)argv[2], NULL, 10);
    s16DpgaGain = CamOsStrtol((char *)argv[3], NULL, 10);
    u8PhyChnCntPerChnGrp = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (u8ChnGrpId != 0xff && (u8PhyChnId >= u8PhyChnCntPerChnGrp || u8ChnGrpId >= pDevImplStatus->u8ChnGrpCnt))
    {
        return FALSE;
    }
    return s16DpgaGain >= AI_DPGA_GAIN_MIN && s16DpgaGain <= AI_DPGA_GAIN_MAX;
}

static MI_S32 _MI_AI_DEBUG_ProcSetDpgaGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_U8                   u8ChnGrp, u8ChnIdx, u8ChnCnt, i;
    MI_U8                   u8IfIdx = 0;
    MI_S16                  s16Gain;

    if (!_MI_AI_IMPL_ProcSetDpgaGainCheckParam(argc, argv, pUsrData) || (pstDev->eDevStatus != E_MI_AI_STATUS_ATTACHED && pstDev->eDevStatus != E_MI_AI_STATUS_STARTED))
    {
        goto illegal;
    }
    u8ChnGrp = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8ChnIdx = CamOsStrtoul((char *)argv[2], NULL, 10);
    s16Gain  = CamOsStrtol((char *)argv[3], NULL, 10);
    u8ChnCnt = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(pstDev->stDevAttr.enSoundMode);
    if (u8ChnGrp != 0xff)
    {
        DBG_INFO(775, "MhalDpgaGain u32DevId[%d] u8ChId[%d] s16Gain[%d].\n", u8DevId, u8ChnGrp * u8ChnCnt + u8ChnIdx, s16Gain);
        if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaGain(u8DevId, u8ChnGrp * u8ChnCnt + u8ChnIdx, s16Gain) != MI_SUCCESS)
        {
            DBG_ERR(785, "Dev%d Chn%d MhalDpgaGain failed.\n", u8DevId, u8ChnGrp * u8ChnCnt + u8ChnIdx);
            handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga gain.\n", u8DevId, u8ChnGrp, u8ChnIdx);
            return MI_SUCCESS;
        }
        pstDev->astChnGrpImplStatus[u8ChnGrp].as16DpgaGain[u8ChnIdx] = s16Gain;
        return MI_SUCCESS;
    }
    for (i = 0; i < 4; i++)
    {
        if (pstDev->aenAiIfs[i] == E_MI_AI_IF_ECHO_A)
        {
            u8IfIdx = i;
            break;
        }
    }
    if (u8ChnIdx >= 2)
    {
        goto illegal;
    }
    DBG_INFO(816, "MhalDpgaGain u32DevId[%d] u8ChId[%d] s16Gain[%d].\n", u8DevId, u8IfIdx * 2 + u8ChnIdx, s16Gain);
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaGain(u8DevId, u8IfIdx * 2 + u8ChnIdx, s16Gain) != MI_SUCCESS)
    {
        DBG_ERR(826, "Dev%d Chn%d MhalDpgaGain failed.\n", u8DevId, u8IfIdx * 2 + u8ChnIdx);
        handle.OnPrintOut(handle, "MI AI device %d failed to set echo dpga gain.\n", u8DevId);
        return MI_SUCCESS;
    }
    pstDev->as16EchoDpgaGain[u8ChnIdx] = s16Gain;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_gain.\n", u8DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr)
{
    char *szName;

    if (enBitWidth >= 2)
    {
        DBG_ERR(354, "[%s:%d] invalid I2s bit width enum value[%d], only support 16/32bit.\n", MI_SYS_Proc_FuncName(), 354, enBitWidth);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (enBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_32:
            szName = "32bit";
            break;
        default:
            szName = "16bit";
            break;
    }
    CamOsSnprintf(bitWidthStr, 15, szName);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr)
{
    char *szName;

    if (enMclk >= 12)
    {
        DBG_ERR(275, "[%s:%d] invalid I2s mclk enum value[%d].\n", MI_SYS_Proc_FuncName(), 275, enMclk);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (enMclk)
    {
        case E_MI_AUDIO_I2S_MCLK_12_288M:
            szName = "12.228M";
            break;
        case E_MI_AUDIO_I2S_MCLK_16_384M:
            szName = "16.384M";
            break;
        case E_MI_AUDIO_I2S_MCLK_18_432M:
            szName = "18.432M";
            break;
        case E_MI_AUDIO_I2S_MCLK_24_576M:
            szName = "24.576M";
            break;
        case E_MI_AUDIO_I2S_MCLK_24M:
            szName = "24M";
            break;
        case E_MI_AUDIO_I2S_MCLK_48M:
            szName = "48M";
            break;
        case E_MI_AUDIO_I2S_MCLK_22_5792M:
            szName = "22.5792M";
            break;
        case E_MI_AUDIO_I2S_MCLK_32_768M:
            szName = "32.768M";
            break;
        case E_MI_AUDIO_I2S_MCLK_36_864M:
            szName = "36.864M";
            break;
        case E_MI_AUDIO_I2S_MCLK_49_152M:
            szName = "49.152M";
            break;
        case E_MI_AUDIO_I2S_MCLK_76_8M:
            szName = "76.8M";
            break;
        default:
            szName = "disable";
            break;
    }
    CamOsSnprintf(mclkStr, 15, szName);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr)
{
    char *szName;

    if (enFormat >= 2)
    {
        DBG_ERR(243, "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n", MI_SYS_Proc_FuncName(), 243, enFormat);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (enFormat)
    {
        case E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB:
            szName = "LEFT-MSB";
            break;
        default:
            szName = "I2S-MSB";
            break;
    }
    CamOsSnprintf(formatStr, 15, szName);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr)
{
    char *szName;

    if (enMode >= 4)
    {
        DBG_ERR(203, "[%s:%d] invalid I2s format enum value[%d], only supports i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n", MI_SYS_Proc_FuncName(), 203, enMode);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (enMode)
    {
        case E_MI_AUDIO_I2S_MODE_I2S_SLAVE:
            szName = "i2s-slave";
            break;
        case E_MI_AUDIO_I2S_MODE_TDM_MASTER:
            szName = "tdm-master";
            break;
        case E_MI_AUDIO_I2S_MODE_TDM_SLAVE:
            szName = "tdm-slave";
            break;
        default:
            szName = "i2s-master";
            break;
    }
    CamOsSnprintf(modeStr, 15, szName);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr)
{
    char *szName;

    switch (enMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            szName = "Mono";
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            szName = "Stereo";
            break;
        case E_MI_AUDIO_SOUND_MODE_4CH:
            szName = "4Ch";
            break;
        case E_MI_AUDIO_SOUND_MODE_6CH:
            szName = "6Ch";
            break;
        case E_MI_AUDIO_SOUND_MODE_8CH:
            szName = "8Ch";
            break;
        case E_MI_AUDIO_SOUND_MODE_10CH:
            szName = "10Ch";
            break;
        case E_MI_AUDIO_SOUND_MODE_12CH:
            szName = "12Ch";
            break;
        case E_MI_AUDIO_SOUND_MODE_14CH:
            szName = "14Ch";
            break;
        case E_MI_AUDIO_SOUND_MODE_16CH:
            szName = "16Ch";
            break;
        default:
            DBG_ERR(137, "[%s:%d] invalid sound mode[%d].\n", MI_SYS_Proc_FuncName(), 137, enMode);
            return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsSnprintf(soundModeStr, 31, szName);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr)
{
    char *p2;

    if (enFormat == E_MI_AUDIO_FORMAT_PCM_S16_LE)
    {
        p2 = "S16_LE";
    }
    else
        p2 = "invalid";
    CamOsSnprintf(formatStr,0x1f,p2);
    return 0;
}

static MI_S32 _MI_AI_IMPL_DevStatusToStr(_MI_AI_Dev_Status_e enDevStatus, char *statusStr)
{
    char *szName;

    if (enDevStatus >= 4)
    {
        DBG_ERR(69, "[%s:%d] invalid device status[%d].\n", MI_SYS_Proc_FuncName(), 69, enDevStatus);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    switch (enDevStatus)
    {
        case E_MI_AI_STATUS_OPENED:
            szName = "opened";
            break;
        case E_MI_AI_STATUS_ATTACHED:
            szName = "attached";
            break;
        case E_MI_AI_STATUS_STARTED:
            szName = "started";
            break;
        default:
            szName = "uninit";
            break;
    }
    CamOsSnprintf(statusStr, 31, szName);
    return MI_SUCCESS;
}

void MI_DEBUG_Ai_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;

    pRegFunc = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));
    if (!pRegFunc)
    {
        DBG_ERR(1564, "fail to alloc mem.\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pRegFunc->OnDumpDevAttr     = _MI_AI_DEBUG_OnDumpDevAttr;
    pRegFunc->OnDumpChannelAttr = _MI_AI_DEBUG_OnDumpChannelAttr;
    pRegFunc->OnExecCmd         = _MI_AI_Debug_OnExecCmd;
    pRegFunc->OnDbgHalInit      = NULL;
    pRegFunc->OnDbgHalDeInit    = NULL;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_AI, pRegFunc, (void ***)&g_pstAiModRefDbgParam) != MI_SUCCESS)
    {
        CamOsMemRelease(pRegFunc);
        DBG_ERR(1594, "ai debug ops register fail\n");
        return;
    }
    CamOsMemRelease(pRegFunc);
    CamOsPrintf("mi ai debug init success\n");
}

void MI_DEBUG_Ai_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AI);
    CamOsPrintf("mi ai debug deinit success\n");
}

static MI_S32 _MI_AI_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    DBG_BANNER(handle, '=', "User Debug Help Info");
    handle.OnPrintOut(handle, "export MI_AI_DUMP_ENABLE=[1/0]\n");
    handle.OnPrintOut(handle, "export MI_AI_DUMP_PATH=[path]\n");
    DBG_BANNER(handle, '=', "Kernel Debug Help Info");
    handle.OnPrintOut(handle, "Dump pcm data of mi channel group:\n");
    handle.OnPrintOut(handle, "\techo dump_mi_chn [ChnGrpId] [Path] [ON/on/1, OFF/off/0] > /proc/mi_modules/mi_ai/mi_ai%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "Dump pcm data of mhal device:\n");
    handle.OnPrintOut(handle, "\techo dump_mhal_chn [Path] [ON/on/1, OFF/off/0] > /proc/mi_modules/mi_ai/mi_ai%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "Set inf gain:\n");
    handle.OnPrintOut(handle, "\techo set_inf_gain [If] [LeftGain] [RightGain] > /proc/mi_modules/mi_ai/mi_ai%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tADC_AB inf id : %d.\n", E_MI_AI_IF_ADC_AB);
    handle.OnPrintOut(handle, "\tADC_CD inf id : %d.\n", E_MI_AI_IF_ADC_CD);
    handle.OnPrintOut(handle, "\tDMIC_A_01 inf id : %d.\n", E_MI_AI_IF_DMIC_A_01);
    handle.OnPrintOut(handle, "\tDMIC_A_23 inf id : %d.\n", E_MI_AI_IF_DMIC_A_23);
    handle.OnPrintOut(handle, "\tDMIC_A_45 inf id : %d.\n", E_MI_AI_IF_DMIC_A_45);
    handle.OnPrintOut(handle, "Set inf mute:\n");
    handle.OnPrintOut(handle, "\techo set_inf_mute [If] [LeftMute] [RightMute] > /proc/mi_modules/mi_ai/mi_ai%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tADC_AB inf id : %d.\n", E_MI_AI_IF_ADC_AB);
    handle.OnPrintOut(handle, "\tADC_CD inf id : %d.\n", E_MI_AI_IF_ADC_CD);
    handle.OnPrintOut(handle, "\tDMIC_A_01 inf id : %d.\n", E_MI_AI_IF_DMIC_A_01);
    handle.OnPrintOut(handle, "\tDMIC_A_23 inf id : %d.\n", E_MI_AI_IF_DMIC_A_23);
    handle.OnPrintOut(handle, "\tDMIC_A_45 inf id : %d.\n", E_MI_AI_IF_DMIC_A_45);
    handle.OnPrintOut(handle, "Set dpga gain:\n");
    handle.OnPrintOut(handle, "\techo set_dpga_gain [ChnGrpId] [ChnId] [Gain] > /proc/mi_modules/mi_ai/mi_ai%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "Set dpga mute:\n");
    handle.OnPrintOut(handle, "\techo set_dpga_mute [ChnGrpId] [ChnId] [Mute] > /proc/mi_modules/mi_ai/mi_ai%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "SinGen:\n");
    handle.OnPrintOut(handle, "\techo singen [SinGen Index] [Enable] > /proc/mi_modules/mi_ai/mi_ai%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tSinGen 0: Device0.\n");
    handle.OnPrintOut(handle, "\tSinGen 1: Device1.\n");
    handle.OnPrintOut(handle, "\tSinGen 2: Device2.\n");
    handle.OnPrintOut(handle, "\tSinGen 3: Device3.\n");
    handle.OnPrintOut(handle, "\tSinGen 10: DMIC_A.\n");
    handle.OnPrintOut(handle, "\tSinGen 11: ADC_AB.\n");
    handle.OnPrintOut(handle, "\tSinGen 12: ADC_CD.\n");
    handle.OnPrintOut(handle, "\tSinGen 13: I2S_RX_A.\n");
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "Set I2S dynamic swap:\n");
    handle.OnPrintOut(handle, "\tCMD:set_i2s_dynamic_swap\n");
    handle.OnPrintOut(handle, "\tPlease refer to the help information of the command.\n");
    handle.OnPrintOut(handle, "Set I2S timing:\n");
    handle.OnPrintOut(handle, "\tCMD:set_i2s_timing\n");
    handle.OnPrintOut(handle, "\tPlease refer to the help information of the command.\n");
    handle.OnPrintOut(handle, "Set DMIC share I2S CLK:\n");
    handle.OnPrintOut(handle, "\tCMD:set_dmic_share_i2s_clk\n");
    handle.OnPrintOut(handle, "\tPlease refer to the help information of the command.\n");
    DBG_BANNER(handle, '=', "Debug Help Info End");
    return MI_SUCCESS;
}

static MI_AUDIO_SampleRate_e _MI_AI_IMPL_GetDevSampleRateFromSinGenId(MI_U8 u8SinGenId)
{
    MI_AUDIO_DEV AiDevId = 0;
    MI_BOOL bFound;

    switch (u8SinGenId)
    {
        case 0:
            bFound = TRUE;
            break;
        case 10:
            bFound = _MI_AI_IMPL_FindIf(E_MI_AI_IF_DMIC_A_01, &AiDevId) || _MI_AI_IMPL_FindIf(E_MI_AI_IF_DMIC_A_23, &AiDevId) || _MI_AI_IMPL_FindIf(E_MI_AI_IF_DMIC_A_45, &AiDevId);
            break;
        case 11:
            bFound = _MI_AI_IMPL_FindIf(E_MI_AI_IF_ADC_AB, &AiDevId);
            break;
        case 12:
            bFound = _MI_AI_IMPL_FindIf(E_MI_AI_IF_ADC_CD, &AiDevId);
            break;
        case 13:
            bFound = _MI_AI_IMPL_FindIf(E_MI_AI_IF_I2S_A_01, &AiDevId);
            break;
        default:
            bFound = FALSE;
            break;
    }
    return bFound ? (*g_pstAiModRefDbgParam)->pDevImplStatus[AiDevId].stDevAttr.enSampleRate : E_MI_AUDIO_SAMPLE_RATE_8000;
}

static MI_S32 _MI_AI_DEBUG_ProcSetIfGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S16 s16Left;
    MI_S16 s16Right;
    MI_U8 u8If = 0;

    if (argc == 4)
    {
        u8If = CamOsStrtoul((char *)argv[1], NULL, 10);
    }
    if (u8If == E_MI_AI_IF_NONE || u8If >= E_MI_AI_IF_MAX)
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_inf_gain.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    s16Left = CamOsStrtol((char *)argv[2], NULL, 10);
    s16Right = CamOsStrtol((char *)argv[3], NULL, 10);
    DBG_INFO(644, "MhalSetIfGain enAiIf[%d] s16LeftIfGain[%d] s16RightIfGain[%d].\n", u8If, s16Left, s16Right);
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetIfGain(u8If, s16Left, s16Right) != MI_SUCCESS)
    {
        DBG_ERR(654, "If[%d] MhalSetIfGain failed.\n", u8If);
        handle.OnPrintOut(handle, "MI AI device %d failed to set inf gain.\n", u8DevId);
        return MI_SUCCESS;
    }
    (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u8If].stGain.s16LeftGain = s16Left;
    (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u8If].stGain.s16RightGain = s16Right;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    static const char *const apcTrigger[] = {"hw-timer", "wdma-irq"};
    _MI_AI_ModRefOps_t *pstOps = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    _MI_AI_IMPL_IfInfo_t *pstIf;
    MI_BOOL abI2sRx[4] = {FALSE};
    MI_U32 u32BusySize = 0;
    MI_U32 u32FreeSize;
    MI_U64 u64PeriodUs;
    MI_S64 s64TriggerUs;
    char szStatus[32] = {0};
    char szFormat[32] = {0};
    char szMode[32] = {0};
    char szIf[16] = {0};
    char szI2sMode[16] = {0};
    char szI2sMclk[16] = {0};
    char szI2sFormat[16] = {0};
    char szI2sBitWidth[16] = {0};
    MI_AUDIO_I2sConfig_t *pstCfg;
    MI_AI_If_e enIf;
    MI_U8 i;

    _MI_AI_IMPL_DevStatusToStr(pstDev->eDevStatus, szStatus);
    _MI_AI_IMPL_AudioFormatToStr(pstDev->stDevAttr.enFormat, szFormat);
    _MI_AI_IMPL_AudioSoundModeToStr(pstDev->stDevAttr.enSoundMode, szMode);
    pstOps->MhalGetCurrDataLen(u8DevId, &u32BusySize);
    u32FreeSize = pstDev->u32DmaBufSize - u32BusySize;
    u64PeriodUs = (MI_U64)pstDev->stDevAttr.u32PeriodSize * 1000000 / pstDev->stDevAttr.enSampleRate;
    DBG_BANNER(handle, '=', "Start AI Dev%d Attr", u8DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  Interleaved  PeriodSize  PeriodToUs\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-11d  %-10d  %-10llu\n\n", szStatus, szFormat, szMode, pstDev->stDevAttr.enSampleRate, pstDev->stDevAttr.bInterleaved, pstDev->stDevAttr.u32PeriodSize, u64PeriodUs);
    handle.OnPrintOut(handle, "Interrupt  TriggerSize  IrqTriggerUs  CurIrqTriggerUs  TriggerIsrCnt  XrunIsrCnt\n");
    s64TriggerUs = CamOsTimeDiff(&pstDev->stLastMonotonicTime, &pstDev->stCurMonotonicTime, CAM_OS_TIME_DIFF_US);
    handle.OnPrintOut(handle, "%-9s  %-11d  %-12llu  %-15lld  %-13d  %-10d\n\n", apcTrigger[pstDev->bUsedDmaInterrupt ? 1 : 0], pstDev->u32TriggerSize, pstDev->u64TriggerUs, s64TriggerUs, CamOsAtomicRead(&pstDev->u32TriggerIsrCnt), CamOsAtomicRead(&pstDev->u32XrunIsrCnt));
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d\n\n", pstDev->u32DmaBufSize, u32BusySize, u32FreeSize, pstDev->u32TmpBufSize);
    handle.OnPrintOut(handle, "MhalChnCnt  MiChnGrpCnt  ReadCountFromMhal\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-17lld\n\n", pstDev->u8MhalChnCnt, pstDev->u8ChnGrpCnt, pstDev->u64ReadDataFromMhalCount);
    for (i = 0; i < pstDev->u8MhalChnCnt / 2; i++)
    {
        CamOsMemset(szIf, 0, sizeof(szIf));
        pstOps->IfToStr(pstDev->aenAiIfs[i], szIf, sizeof(szIf));
        handle.OnPrintOut(handle, "If Slot[%d]: %s\n", i, szIf);
    }
    handle.OnPrintOut(handle, "\n");
    if (pstDev->enEchoAmount != 0)
    {
        handle.OnPrintOut(handle, "Echo Gain:\n");
        handle.OnPrintOut(handle, "(%-4d, %-4d)\n\n", pstDev->as16EchoDpgaGain[0], pstDev->as16EchoDpgaGain[1]);
    }
    for (i = 0; i < pstDev->u8MhalChnCnt / 2; i++)
    {
        enIf = pstDev->aenAiIfs[i];
        CamOsMemset(szIf, 0, sizeof(szIf));
        pstOps->IfToStr(enIf, szIf, sizeof(szIf));
        pstIf = &(*(*g_pstAiModRefDbgParam)->pIfImplInfo)[enIf];
        handle.OnPrintOut(handle, "%-10s: Gain(%-4d,%-4d) Mute(%-d,%-d)\n", szIf, pstIf->stGain.s16LeftGain, pstIf->stGain.s16RightGain, pstIf->stMute.bLeftMute, pstIf->stMute.bRightMute);
        if (enIf >= E_MI_AI_IF_I2S_A_01 && enIf <= E_MI_AI_IF_I2S_A_ef)
        {
            abI2sRx[0] = TRUE;
        }
        else if (enIf >= E_MI_AI_IF_I2S_B_01 && enIf <= E_MI_AI_IF_I2S_B_ef)
        {
            abI2sRx[1] = TRUE;
        }
        else if (enIf >= E_MI_AI_IF_I2S_C_01 && enIf <= E_MI_AI_IF_I2S_C_ef)
        {
            abI2sRx[2] = TRUE;
        }
        else if (enIf >= E_MI_AI_IF_I2S_D_01 && enIf <= E_MI_AI_IF_I2S_D_ef)
        {
            abI2sRx[3] = TRUE;
        }
    }
    handle.OnPrintOut(handle, "\n");
    for (i = 0; i < 4; i++)
    {
        if (abI2sRx[i])
        {
            pstCfg = &(*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[i].stExteCfg;
            _MI_AI_IMPL_I2sModeToStr(pstCfg->enMode, szI2sMode);
            _MI_AI_IMPL_I2sFormatToStr(pstCfg->enFormat, szI2sFormat);
            _MI_AI_IMPL_I2sMclkToStr(pstCfg->enMclk, szI2sMclk);
            _MI_AI_IMPL_I2sBitWidthToStr(pstCfg->enBitWidth, szI2sBitWidth);
            DBG_BANNER(handle, '-', "I2S RX %c", 'A' + i);
            handle.OnPrintOut(handle, "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
            handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n", szI2sMode, szI2sMclk, szI2sFormat, pstCfg->bSyncClock, pstCfg->u32TdmSlots, szI2sBitWidth, pstCfg->enSampleRate);
            DBG_BANNER(handle, '-', "-");
        }
    }
    DBG_BANNER(handle, '=', "End AI Dev%d Attr", u8DevId);
    return MI_SUCCESS;
}
