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
#include "../aio/hal_common/mhal_audio_common.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "../ao/mi_ao_impl_datatype.h"
#include "hal_debug.h"

static MI_S32 _MI_AO_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_AO_BEBUG_ProcSetDpgaVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetIfVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetChnMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcDumpPcmData(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

_MI_AO_ModRefOpsParam_t **g_pstAoModRefDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astAoDbgFsCmds[10] = {
    {.pu8Cmd = "set_dpga_volume", .fpExecCmd = _MI_AO_BEBUG_ProcSetDpgaVolume},
    {.pu8Cmd = "set_inf_volume", .fpExecCmd = _MI_AO_DEBUG_ProcSetIfVolume},
    {.pu8Cmd = "set_dpga_mute", .fpExecCmd = _MI_AO_DEBUG_ProcSetDpgaMute},
    {.pu8Cmd = "set_inf_mute", .fpExecCmd = _MI_AO_DEBUG_ProcSetIfMute},
    {.pu8Cmd = "singen", .fpExecCmd = _MI_AO_DEBUG_ProcSinGen},
    {.pu8Cmd = "set_chn_mode", .fpExecCmd = _MI_AO_DEBUG_ProcSetChnMode},
    {.pu8Cmd = "dump_data", .fpExecCmd = _MI_AO_DEBUG_ProcDumpPcmData},
    {.pu8Cmd = "set_i2s_dynamic_swap", .fpExecCmd = _MI_AO_DEBUG_ProcSetI2sDynamicSwap},
    {.pu8Cmd = "set_i2s_timing", .fpExecCmd = _MI_AO_DEBUG_ProcSetI2sTiming},
    {.pu8Cmd = "help", .fpExecCmd = _MI_AO_DEBUG_OnHelp},
};

static __always_inline MI_BOOL _MI_AO_IMPL_ProcIsOnString(const char *str)
{
    return DBG_STR_IS(str, "ON") || DBG_STR_IS(str, "on") || DBG_STR_IS(str, "1");
}

static __always_inline MI_BOOL _MI_AO_IMPL_ProcIsOffString(const char *str)
{
    return DBG_STR_IS(str, "OFF") || DBG_STR_IS(str, "off") || DBG_STR_IS(str, "0");
}

static MI_BOOL _MI_AO_IMPL_CheckSinGenId(MI_U8 u8SinGenId)
{
    return u8SinGenId == 0;
}

static MI_BOOL _MI_AO_IMPL_ProcDumpPcmDataCheckParam(MI_U8 argc, MI_U8 **argv)
{
    char *enableDump;

    if (argc != 3)
    {
        return FALSE;
    }
    enableDump = (char *)argv[2];
    return _MI_AO_IMPL_ProcIsOnString(enableDump) || _MI_AO_IMPL_ProcIsOffString(enableDump);
}

static MI_BOOL _MI_AO_IMPL_ProcGetDumpEnable(char *enableDump)
{
    return _MI_AO_IMPL_ProcIsOnString(enableDump);
}

static MI_S32 _MI_AO_DEBUG_ProcDumpPcmData(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = &(*g_pstAoModRefDbgParam)->pDevImplStatus[u8DevId];
    MI_BOOL bEnableDump;
    char *dumpPath;

    if (!_MI_AO_IMPL_ProcDumpPcmDataCheckParam(argc, argv) || pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        goto ILLEGAL;
    }
    dumpPath = (char *)argv[1];
    bEnableDump = _MI_AO_IMPL_ProcGetDumpEnable((char *)argv[2]);
    if (bEnableDump == TRUE && pDevImplStatus->bDumpEnable == FALSE)
    {
        if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->OpenDumpPcmFile(pDevImplStatus, dumpPath) != MI_SUCCESS)
        {
            goto ILLEGAL;
        }
        pDevImplStatus->bDumpEnable = bEnableDump;
    }
    else if (bEnableDump == FALSE && pDevImplStatus->bDumpEnable == TRUE)
    {
        (*g_pstAoModRefDbgParam)->pstAoProcfsOps->CloseDumpPcmFile(pDevImplStatus);
        pDevImplStatus->bDumpEnable = bEnableDump;
    }
    return MI_SUCCESS;

ILLEGAL:
    DBG_ERR(1075, "MI AO device %d illegal parameter in dump_data.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 s32Ret;
    char *str;
    mi_sys_ModuleDevProcDbgFsCmd_t *pVal;
    int s32Val;
    MI_U8 *str1;

    pVal = g_astAoDbgFsCmds;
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
    } while (s32Val != 10);
    DBG_ERR(1353, "no parsed cmd.\n");
    _MI_AO_DEBUG_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return 0;
}

static MI_S32 _MI_AO_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AUDIO_I2sInfo_t *pI2sConfig;
    MI_AO_If_e enAoIf;
    char *optionStr;
    MI_S32 s32I2sIdx;
    char *ifStr;

    if (argc == 2 && DBG_STR_IS(argv[1], "help"))
    {
        DBG_BANNER(handle, '-', "-");
        handle.OnPrintOut(handle,
                          "OPPORTUNITY:(MI_AO_Open, MI_AO_SetI2SConfig)----After open AO device, before set I2S config.\n"
                          "USAGE:echo set_i2s_timing [If] [--pgm/--width/--inv_bck/--inv_wck/--short_ff_mode] [parameter] [enable] > /proc/mi_modules/mi_ao/mi_ao%d\n",
                          u8DevId);
        handle.OnPrintOut(handle,
                          "[If] I2S_A/I2S_B\n"
                          "[parameter] --pgm, 0/1; --width, u8_val; --inv_bck, 0/1; --inv_wck, 0/1; --short_ff_mode, 1/2/3\n"
                          "[enable] 0/1\n"
                          "EXAMPLE:echo set_i2s_timing I2S_A --inv_bck 1 1 > /proc/mi_modules/mi_ao/mi_ao0\n");
        DBG_BANNER(handle, '-', "-");
        return MI_SUCCESS;
    }
    if (argc != 5)
    {
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_i2s_timing.\n", u8DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    ifStr = (char *)argv[1];
    optionStr = (char *)argv[2];
    handle.OnPrintOut(handle, "ifStr:%s|optionStr:%s|%d|%d\n", ifStr, optionStr, CamOsStrtoul((char *)argv[3], NULL, 10), CamOsStrtoul((char *)argv[4], NULL, 10));
    if (DBG_STR_IS(ifStr, "I2S_A"))
    {
        enAoIf = E_MI_AO_IF_I2S_A;
    }
    else if (DBG_STR_IS(ifStr, "I2S_B"))
    {
        enAoIf = E_MI_AO_IF_I2S_B;
    }
    else
    {
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_i2s_timing.\n", u8DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((*(*g_pstAoModRefDbgParam)->pIfImplInfo)[(MI_S8)(*g_pstAoModRefDbgParam)->pstAoProcfsOps->GetIfIndex(enAoIf)].eIfStatus != E_MI_AO_IF_STATUS_UNINIT)
    {
        handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AO_Open, MI_AO_SetI2SConfig)----After open AO device, before set I2S config.\n");
        return MI_AO_ERR_BUSY;
    }
    s32I2sIdx = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->I2sIfToI2sSet(enAoIf);
    if (s32I2sIdx == -1)
    {
        DBG_ERR(1215, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pI2sConfig = &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[s32I2sIdx];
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
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pI2sConfig->stInteCfg.bDetailNeed = CamOsStrtoul((char *)argv[4], NULL, 10);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_AO_If_e enAoIf;
    MI_BOOL bSwap02;
    MI_BOOL bSwap04;
    MI_BOOL bSwapLR;
    MI_BOOL bSwap08;
    char *ifStr;

    if (argc == 2 && DBG_STR_IS(argv[1], "help"))
    {
        DBG_BANNER(handle, '-', "-");
        handle.OnPrintOut(handle,
                          "OPPORTUNITY:(MI_AO_Open, MI_AO_Close)----After open AO device, before close AO device.\n"
                          "USAGE:echo set_i2s_dynamic_swap [If] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8] > /proc/mi_modules/mi_ao/mi_ao%d\n"
                          "[If] I2S_A/I2S_B\n"
                          "[bSwap_X_X] 0/1\n",
                          u8DevId);
        handle.OnPrintOut(handle, "EXAMPLE:echo set_i2s_dynamic_swap I2S_A 1 0 0 0 > /proc/mi_modules/mi_ao/mi_ao0\n");
        DBG_BANNER(handle, '-', "-");
        return MI_SUCCESS;
    }
    if (argc != 6)
    {
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_i2s_dynamic_swap.\n", u8DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    ifStr = (char *)argv[1];
    bSwap02 = CamOsStrtoul((char *)argv[2], NULL, 10);
    bSwap04 = CamOsStrtoul((char *)argv[3], NULL, 10);
    bSwapLR = CamOsStrtoul((char *)argv[4], NULL, 10);
    bSwap08 = CamOsStrtoul((char *)argv[5], NULL, 10);
    handle.OnPrintOut(handle, "ifStr:%s|bSwap_0_2:%d|bSwap_0_4:%d|bSwap_L_R:%d|bSwap_0_8:%d\n", ifStr, bSwap02, bSwap04, bSwapLR, bSwap08);
    if (DBG_STR_IS(ifStr, "I2S_A"))
    {
        enAoIf = E_MI_AO_IF_I2S_A;
    }
    else if (DBG_STR_IS(ifStr, "I2S_B"))
    {
        enAoIf = E_MI_AO_IF_I2S_B;
    }
    else
    {
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_i2s_dynamic_swap.\n", u8DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetI2sTxChSwap(enAoIf, bSwap02, bSwap04, bSwapLR, bSwap08) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AO failed to call MHAL.\n");
        return MI_AO_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_ProcSetChnMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_AO_ChannelMode_e     enChannelMode;

    if (argc != 2)
    {
        goto illegal;
    }
    enChannelMode = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (enChannelMode > E_MI_AO_CHANNEL_MODE_ONLY_RIGHT)
    {
        DBG_ERR(967, "The entered enChannelMode is invalid.\n");
        goto illegal;
    }
    pDevImplStatus = (*g_pstAoModRefDbgParam)->pDevImplStatus;
    if (pDevImplStatus[u8DevId].stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO
        && (enChannelMode == E_MI_AO_CHANNEL_MODE_STEREO || enChannelMode == E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT
            || enChannelMode == E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT || enChannelMode == E_MI_AO_CHANNEL_MODE_EXCHANGE))
    {
        DBG_ERR(977, "[%s:%d] Channel mode[%d] and sound mode[%d] does not match.\n", MI_SYS_Proc_FuncName(), 977, enChannelMode,
                pDevImplStatus[u8DevId].stDevAttr.enSoundMode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    DBG_INFO(979, "MhalSetChannelMode u32DevId[%d] enChannelMode[%d].\n", u8DevId, enChannelMode);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetChannelMode(u8DevId, enChannelMode) != MI_SUCCESS)
    {
        DBG_ERR(983, "MI AO device %d failed to call MhalSetChannelMode, Channel Mode[%d].\n", u8DevId, enChannelMode);
        return MI_SUCCESS;
    }
    DBG_INFO(988, "MI AO device %d call MhalSetChannelMode successfully, Channel Mode[%d].\n", u8DevId, enChannelMode);
    pDevImplStatus[u8DevId].stDevAttr.enChannelMode = enChannelMode;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_chn_mode.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_DEBUG_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8SinGenId;
    MI_BOOL bEnable;
    MI_S32 s32Ret;

    if (argc == 3)
    {
        u8SinGenId = CamOsStrtoul((char *)argv[1], NULL, 10);
        bEnable = CamOsStrtoul((char *)argv[2], NULL, 10);
        if (_MI_AO_IMPL_CheckSinGenId(u8SinGenId))
        {
            if (bEnable)
            {
                s32Ret = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSineGenStart(u8SinGenId, (*g_pstAoModRefDbgParam)->pDevImplStatus[u8SinGenId].stDevAttr.enSampleRate);
            }
            else
            {
                s32Ret = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSineGenStop(u8SinGenId);
            }
            if (s32Ret == MI_SUCCESS)
            {
                return MI_SUCCESS;
            }
        }
    }
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in singen.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_AO_If_e enAoIf;
    MI_BOOL    bLeftMute, bRightMute;
    MI_S8      s8IfIdx;

    if (argc != 4)
    {
        goto illegal;
    }
    enAoIf = CamOsStrtoul((char *)argv[1], NULL, 10);
    bLeftMute = CamOsStrtoul((char *)argv[2], NULL, 10);
    bRightMute = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (enAoIf - E_MI_AO_IF_DAC_AB >= 0x20)
    {
        goto illegal;
    }
    s8IfIdx = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(831, "MI AO device can not identify this interface[%d].\n", enAoIf);
        goto illegal;
    }
    DBG_INFO(835, "MhalSetIfMute enAoIf[%d] bEnable[%d,%d].\n", enAoIf, bLeftMute, bRightMute);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetIfMute(enAoIf, bLeftMute, bRightMute) != MI_SUCCESS)
    {
        DBG_ERR(844, "enAoIf[%d] MhalSetIfMute failed.\n", enAoIf);
        goto illegal;
    }
    (*(*g_pstAoModRefDbgParam)->pIfImplInfo)[s8IfIdx].stMute.bLeftMute = bLeftMute;
    (*(*g_pstAoModRefDbgParam)->pIfImplInfo)[s8IfIdx].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_inf_mute.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev;
    MI_AO_GainFading_e      enFading;
    MI_BOOL                 bLeft, bRight;

    if (argc != 4)
    {
        goto illegal;
    }
    bLeft    = CamOsStrtoul((char *)argv[1], NULL, 10);
    bRight   = CamOsStrtoul((char *)argv[2], NULL, 10);
    enFading = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstDev   = &(*g_pstAoModRefDbgParam)->pDevImplStatus[u8DevId];
    DBG_INFO(768, "MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u8DevId, 0, bLeft, enFading);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaMute(u8DevId, 0, bLeft, enFading) != MI_SUCCESS)
    {
        DBG_ERR(778, "Dev%d MhalDpgaMute failed.\n", u8DevId);
        goto illegal;
    }
    pstDev->astDpgaInfo[0].bDpgaMute = bLeft;
    pstDev->astDpgaInfo[0].enFading  = enFading;
    DBG_INFO(782, "MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u8DevId, 1, bRight, enFading);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaMute(u8DevId, 1, bRight, enFading) != MI_SUCCESS)
    {
        DBG_ERR(792, "Dev%d MhalDpgaMute failed.\n", u8DevId);
        goto illegal;
    }
    pstDev->astDpgaInfo[1].bDpgaMute = bRight;
    pstDev->astDpgaInfo[1].enFading  = enFading;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_dpga_mute.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_DEBUG_ProcSetIfVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_AO_If_e enAoIf;
    MI_S16    s16Left, s16Right;
    MI_S8      s8IfIdx;

    if (argc != 4)
    {
        goto illegal;
    }
    enAoIf = CamOsStrtoul((char *)argv[1], NULL, 10);
    s16Left = CamOsStrtol((char *)argv[2], NULL, 10);
    s16Right = CamOsStrtol((char *)argv[3], NULL, 10);
    if (enAoIf - E_MI_AO_IF_DAC_AB >= 0x20)
    {
        goto illegal;
    }
    s8IfIdx = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(723, "MI AO device can not identify this interface[%d].\n", enAoIf);
        goto illegal;
    }
    DBG_INFO(727, "MhalSetIfGain enAoIf[%d] s16IfGain[%d,%d].\n", enAoIf, s16Left, s16Right);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetIfGain(enAoIf, s16Left, s16Right) != MI_SUCCESS)
    {
        DBG_ERR(736, "enAoIf[%d] MhalSetIfGain failed.\n", enAoIf);
        goto illegal;
    }
    (*(*g_pstAoModRefDbgParam)->pIfImplInfo)[s8IfIdx].stGain.s16LeftIfGain = s16Left;
    (*(*g_pstAoModRefDbgParam)->pIfImplInfo)[s8IfIdx].stGain.s16RightIfGain = s16Right;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_inf_gain.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_GetCompensationTimeUs(MI_AUDIO_SoundMode_e enSoundMode, MI_AUDIO_SampleRate_e enSampleRate)
{
    return 40 / (enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO ? 1 : 2) * 1000000 / enSampleRate;
}

static MI_S32 _MI_AO_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr)
{
    char *p2;

    if (enBitWidth == E_MI_AUDIO_BIT_WIDTH_16)
    {
        p2 = "16bit";
    }
    else if (enBitWidth == E_MI_AUDIO_BIT_WIDTH_32)
    {
        p2 = "32bit";
    }
    else
        p2 = "Unknown";
    CamOsSnprintf(bitWidthStr,0xf,p2);
    return 0;
}

static MI_S32 _MI_AO_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr)
{
    char *szName;

    if (enMclk >= 12)
    {
        DBG_ERR(341, "[%s:%d] invalid I2s mclk enum value[%d].\n", MI_SYS_Proc_FuncName(), 341, enMclk);
        return MI_AO_ERR_ILLEGAL_PARAM;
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

static MI_S32 _MI_AO_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr)
{
    MI_S32 s32Res;
    char *szFmt;

    if (enFormat < 2)
    {
        if (enFormat == E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB)
        {
            szFmt = "LEFT-MSB";
        }
        else
        {
            szFmt = "I2S-MSB";
        }
        CamOsSnprintf(formatStr, 15, szFmt);
        s32Res = 0;
    }
    else
    {
        DBG_ERR(309, "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n", MI_SYS_Proc_FuncName(), 309, enFormat);
        s32Res = MI_AO_ERR_ILLEGAL_PARAM;
    }
    return s32Res;
}

static MI_S32 _MI_AO_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr)
{
    MI_S32 s32Res;
    char *szFmt;

    if (enMode < 4)
    {
        if (enMode == E_MI_AUDIO_I2S_MODE_TDM_MASTER)
        {
            szFmt = "tdm-master";
        }
        else if (enMode == E_MI_AUDIO_I2S_MODE_TDM_SLAVE)
        {
            szFmt = "tdm-slave";
        }
        else if (enMode == E_MI_AUDIO_I2S_MODE_I2S_SLAVE)
        {
            szFmt = "i2s-slave";
        }
        else
        {
            szFmt = "i2s-master";
        }
        CamOsSnprintf(modeStr, 15, szFmt);
        s32Res = 0;
    }
    else
    {
        DBG_ERR(269, "[%s:%d] invalid I2s format enum value[%d], only supports i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n", MI_SYS_Proc_FuncName(), 269, enMode);
        s32Res = MI_AO_ERR_ILLEGAL_PARAM;
    }
    return s32Res;
}

static MI_S32 _MI_AO_IMPL_MiAllIfToStr(MI_AO_If_e enAoIf, char *str)
{
    CamOsMemset(str,0,0x40);
    if ((int)(enAoIf << 0x1f) < 0)
        CamOsStrcat(str,"DAC_AB ");
    if ((int)(enAoIf << 0x1e) < 0)
        CamOsStrcat(str,"DAC_CD ");
    if ((int)(enAoIf << 0x1d) < 0)
        CamOsStrcat(str,"I2S_A ");
    if ((int)(enAoIf << 0x1c) < 0)
        CamOsStrcat(str,"I2S_B ");
    if ((int)(enAoIf << 0x1b) < 0)
        CamOsStrcat(str,"ECHO_A ");
    if ((int)(enAoIf << 0x1a) < 0)
        CamOsStrcat(str,"HDMI_A ");
    return 0;
}

static MI_S32 _MI_AO_IMPL_AudioChannelModeToStr(MI_AO_ChannelMode_e enMode, char *channelModeStr)
{
    char *szName;

    switch (enMode)
    {
        case E_MI_AO_CHANNEL_MODE_STEREO:
            szName = "Stereo";
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_MONO:
            szName = "DoubleMono";
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT:
            szName = "DoubleLeft";
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT:
            szName = "DoubleRight";
            break;
        case E_MI_AO_CHANNEL_MODE_EXCHANGE:
            szName = "Exchange";
            break;
        case E_MI_AO_CHANNEL_MODE_ONLY_LEFT:
            szName = "OnlyLeft";
            break;
        case E_MI_AO_CHANNEL_MODE_ONLY_RIGHT:
            szName = "OnlyRight";
            break;
        default:
            return MI_SUCCESS;
    }
    CamOsSnprintf(channelModeStr, 15, "%s", szName);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr)
{
    char *p2;

    if (enMode == E_MI_AUDIO_SOUND_MODE_MONO)
    {
        p2 = "Mono";
    }
    else if (enMode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        p2 = "Stereo";
    }
    else
        p2 = "Unknown";
    CamOsSnprintf(soundModeStr,0xf,p2);
    return 0;
}

static MI_S32 _MI_AO_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr)
{
    char *p2;

    if (enFormat == E_MI_AUDIO_FORMAT_PCM_S16_LE)
    {
        p2 = "S16_LE";
    }
    else
        p2 = "invalid";
    CamOsSnprintf(formatStr,0xf,p2);
    return 0;
}

static MI_S32 _MI_AO_IMPL_DevStatusToStr(_MI_AO_Dev_Status_e enDevStatus, char *statusStr)
{
    char *p2;

    if (enDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        p2 = "uninit";
    }
    else
    {
        if (enDevStatus != E_MI_AO_STATUS_OPENED)
            return 0;
        p2 = "opened";
    }
    CamOsSnprintf(statusStr,0xf,p2);
    return 0;
}

void MI_DEBUG_Ao_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;

    pRegFunc = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));
    if (!pRegFunc)
    {
        DBG_ERR(1368, "fail to alloc mem.\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pRegFunc->OnDumpDevAttr  = _MI_AO_DEBUG_OnDumpDevAttr;
    pRegFunc->OnExecCmd      = _MI_AO_Debug_OnExecCmd;
    pRegFunc->OnDbgHalInit   = NULL;
    pRegFunc->OnDbgHalDeInit = NULL;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_AO, pRegFunc, (void ***)&g_pstAoModRefDbgParam) != MI_SUCCESS)
    {
        CamOsMemRelease(pRegFunc);
        DBG_ERR(1396, "ao debug ops register fail\n");
        return;
    }
    CamOsMemRelease(pRegFunc);
    CamOsPrintf("mi ao debug init success\n");
}

void MI_DEBUG_Ao_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AO);
    CamOsPrintf("mi ao debug deinit success.\n");
}

static MI_S32 _MI_AO_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    DBG_BANNER(handle, '=', "User Debug Help Info");
    handle.OnPrintOut(handle, "export MI_AO_DUMP_ENABLE=[1/0]\n");
    handle.OnPrintOut(handle, "export MI_AO_DUMP_PATH=[path]\n");
    DBG_BANNER(handle, '=', "Kernel Debug Help Info");
    handle.OnPrintOut(handle, "Dump pcm data:\n");
    handle.OnPrintOut(handle, "\techo dump_data [Path] [ON/on/1, OFF/off/0] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "Set inf volume:\n");
    handle.OnPrintOut(handle, "\techo set_inf_volume [If] [LeftVolume] [RightVolume] > /proc/mi_modules/mi_ao/mi_ao%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tDAC_AB inf id : %d.\n", E_MI_AO_IF_DAC_AB);
    handle.OnPrintOut(handle, "\tDAC_CD inf id : %d.\n", E_MI_AO_IF_DAC_CD);
    handle.OnPrintOut(handle, "\tI2S_A inf id : %d.\n", E_MI_AO_IF_I2S_A);
    handle.OnPrintOut(handle, "\tI2S_B inf id : %d.\n", E_MI_AO_IF_I2S_B);
    handle.OnPrintOut(handle, "\tECHO_A inf id : %d.\n", E_MI_AO_IF_ECHO_A);
    handle.OnPrintOut(handle, "\tHDMI_A inf id : %d.\n\n", E_MI_AO_IF_HDMI_A);
    handle.OnPrintOut(handle, "Set inf mute:\n");
    handle.OnPrintOut(handle, "\techo set_inf_mute [If] [LeftMute] [RightMute] > /proc/mi_modules/mi_ao/mi_ao%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tDAC_AB inf id : %d.\n", E_MI_AO_IF_DAC_AB);
    handle.OnPrintOut(handle, "\tDAC_CD inf id : %d.\n", E_MI_AO_IF_DAC_CD);
    handle.OnPrintOut(handle, "\tI2S_A inf id : %d.\n", E_MI_AO_IF_I2S_A);
    handle.OnPrintOut(handle, "\tI2S_B inf id : %d.\n", E_MI_AO_IF_I2S_B);
    handle.OnPrintOut(handle, "\tECHO_A inf id : %d.\n", E_MI_AO_IF_ECHO_A);
    handle.OnPrintOut(handle, "\tHDMI_A inf id : %d.\n\n", E_MI_AO_IF_HDMI_A);
    handle.OnPrintOut(handle, "Set dpga volume:\n");
    handle.OnPrintOut(handle, "\techo set_dpga_volume [LeftVolume] [RightVolume] [Fading] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "Set dpga mute:\n");
    handle.OnPrintOut(handle, "\techo set_dpga_mute [LeftMute] [RightMute] [Fading] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u8DevId);
    handle.OnPrintOut(handle, "SinGen:\n");
    handle.OnPrintOut(handle, "\techo singen [SinGen Index] [Enable] > /proc/mi_modules/mi_ao/mi_ao%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tSinGen 0: Device0.\n");
    handle.OnPrintOut(handle, "\tSinGen 1: Device1.\n");
    handle.OnPrintOut(handle, "\tSinGen 2: Device2.\n");
    handle.OnPrintOut(handle, "\tSinGen 3: Device3.\n\n");
    handle.OnPrintOut(handle, "Set channel mode:\n");
    handle.OnPrintOut(handle, "\techo set_chn_mode [channelMode] > /proc/mi_modules/mi_ao/mi_ao%d\n", u8DevId);
    handle.OnPrintOut(handle, "\tchannelMode[0]:Stereo\n");
    handle.OnPrintOut(handle, "\tchannelMode[1]:DoubleMono\n");
    handle.OnPrintOut(handle, "\tchannelMode[2]:DoubleLeft\n");
    handle.OnPrintOut(handle, "\tchannelMode[3]:DoubleRight\n");
    handle.OnPrintOut(handle, "\tchannelMode[4]:Exchange\n");
    handle.OnPrintOut(handle, "\tchannelMode[5]:OnlyLeft\n");
    handle.OnPrintOut(handle, "\tchannelMode[6]:OnlyRight\n");
    handle.OnPrintOut(handle, "Set I2S dynamic swap:\n");
    handle.OnPrintOut(handle, "\tCMD:set_i2s_dynamic_swap\n");
    handle.OnPrintOut(handle, "\tPlease refer to the help information of the command.\n");
    handle.OnPrintOut(handle, "Set I2S timing:\n");
    handle.OnPrintOut(handle, "\tCMD:set_i2s_timing\n");
    handle.OnPrintOut(handle, "\tPlease refer to the help information of the command.\n");
    DBG_BANNER(handle, '=', "Debug Help Info End");
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_BEBUG_ProcSetDpgaVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev;
    MI_AO_GainFading_e enFading;
    MI_S16 s16Left;
    MI_S16 s16Right;

    if (argc != 4)
    {
        goto illegal;
    }
    s16Left = CamOsStrtol((char *)argv[1], NULL, 10);
    s16Right = CamOsStrtol((char *)argv[2], NULL, 10);
    enFading = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (s16Left < -508 || s16Left > 512 || s16Right < -508 || s16Right > 512)
    {
        goto illegal;
    }
    pstDev = &(*g_pstAoModRefDbgParam)->pDevImplStatus[u8DevId];
    DBG_INFO(659, "MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u8DevId, 0, s16Left, enFading);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaGain(u8DevId, 0, s16Left, enFading) != MI_SUCCESS)
    {
        DBG_ERR(669, "Dev%d MhalDpgaGain failed.\n", u8DevId);
        goto illegal;
    }
    pstDev->astDpgaInfo[0].s16DpgaGain = s16Left;
    pstDev->astDpgaInfo[0].enFading = enFading;
    DBG_INFO(673, "MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u8DevId, 1, s16Right, enFading);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaGain(u8DevId, 1, s16Right, enFading) != MI_SUCCESS)
    {
        DBG_ERR(683, "Dev%d MhalDpgaGain failed.\n", u8DevId);
        goto illegal;
    }
    pstDev->astDpgaInfo[1].s16DpgaGain = s16Right;
    pstDev->astDpgaInfo[1].enFading = enFading;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_dpga_gain.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    static const MI_AO_If_e aenIf[] = {E_MI_AO_IF_DAC_AB, E_MI_AO_IF_DAC_CD, E_MI_AO_IF_I2S_A, E_MI_AO_IF_I2S_B, E_MI_AO_IF_ECHO_A, E_MI_AO_IF_HDMI_A};
    _MI_AO_ModRefOps_t *pstOps = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    _MI_AO_IfInfo_t *pstIf;
    MI_U32 u32BusySize = 0;
    MI_U32 u32FreeSize = 0;
    MI_S64 s64XrunUs;
    char szStatus[16] = {0};
    char szFormat[16] = {0};
    char szMode[16] = {0};
    char szChnMode[16] = {0};
    char szIf[64] = {0};
    char szLeftIf[64] = {0};
    char szRightIf[64] = {0};
    char szI2sMode[16] = {0};
    char szI2sMclk[16] = {0};
    char szI2sFormat[16] = {0};
    char szI2sBitWidth[16] = {0};
    MI_AUDIO_I2sConfig_t *pstCfg;
    int i;

    if (!pUsrData)
    {
        DBG_ERR(486, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    _MI_AO_IMPL_DevStatusToStr(pstDev->eDevStatus, szStatus);
    _MI_AO_IMPL_AudioFormatToStr(pstDev->stDevAttr.enFormat, szFormat);
    _MI_AO_IMPL_AudioSoundModeToStr(pstDev->stDevAttr.enSoundMode, szMode);
    _MI_AO_IMPL_AudioChannelModeToStr(pstDev->stDevAttr.enChannelMode, szChnMode);
    if (pstOps->MhalGetCurrDataLen(u8DevId, &u32BusySize) == 0)
    {
        u32FreeSize = pstDev->stDmaBufInfo.u32BufSize - u32BusySize;
    }
    s64XrunUs = pstDev->u64LastStart2XrunUs;
    if (s64XrunUs != 0)
    {
        s64XrunUs += _MI_AO_GetCompensationTimeUs(pstDev->stDevAttr.enSoundMode, pstDev->stDevAttr.enSampleRate);
    }
    DBG_BANNER(handle, '=', "MI AO Dev%d Info", u8DevId);
    DBG_BANNER(handle, '-', "Start AO Dev%d Attr", u8DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  PeriodSize  ChannelMode  MixerSampleRate\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-10d  %-11s  %-15d\n\n", szStatus, szFormat, szMode, pstDev->stDevAttr.enSampleRate, pstDev->stDevAttr.u32PeriodSize, szChnMode, pstDev->stDevAttr.enMixerSampleRate);
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize  bStart  bPause  FrmCnt\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d  %-6d  %-6d  %-lld\n\n", pstDev->stDmaBufInfo.u32BufSize, u32BusySize, u32FreeSize, pstDev->stTmpBufInfo.u32BufSize, pstDev->bStartDma, pstDev->bPauseDma, pstDev->u64WriteTotalFrmCnt);
    handle.OnPrintOut(handle, "bXrun  XrunIsrCnt  LastStart2XrunUs  LastStart2XrunBytes  LastAppWriteSize\n");
    handle.OnPrintOut(handle, "%-5d  %-10d  %-16lld  %-19lld  %-16d\n\n", pstDev->bXrun, CamOsAtomicRead(&pstDev->u32XrunIsrCnt), s64XrunUs, pstDev->u64LastStart2XrunBytes, pstDev->u32LastAppWriteSize);
    handle.OnPrintOut(handle, "DpgaGain    DpgaMute\n");
    handle.OnPrintOut(handle, "(%-4d,%-4d) (%d,%d)\n\n", pstDev->astDpgaInfo[0].s16DpgaGain, pstDev->astDpgaInfo[1].s16DpgaGain, pstDev->astDpgaInfo[0].bDpgaMute, pstDev->astDpgaInfo[1].bDpgaMute);
    _MI_AO_IMPL_MiAllIfToStr(pstDev->enAoIf, szIf);
    handle.OnPrintOut(handle, "MI If : %s\n", szIf);
    pstOps->MhalGetLeftIfToStr(pstDev, szLeftIf, sizeof(szLeftIf));
    handle.OnPrintOut(handle, "%-14s:%s\n", "Mhal Left If", szLeftIf);
    pstOps->MhalGetRightIfToStr(pstDev, szRightIf, sizeof(szRightIf));
    handle.OnPrintOut(handle, "%-14s:%s\n", "Mhal Right If", szRightIf);
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "If Info:\n");
    for (i = 0; i < 6; i++)
    {
        CamOsMemset(szIf, 0, sizeof(szIf));
        pstOps->IfToStr(aenIf[i], szIf, sizeof(szIf));
        pstIf = &(*(*g_pstAoModRefDbgParam)->pIfImplInfo)[i];
        handle.OnPrintOut(handle, "%-7s: Volume(%-4d,%-4d) Mute(%d,%d) bIsMixing:%d\n", szIf, pstIf->stGain.s16LeftIfGain, pstIf->stGain.s16RightIfGain, pstIf->stMute.bLeftMute, pstIf->stMute.bRightMute, (aenIf[i] & pstDev->enAoIfIsMixing) != 0);
    }
    handle.OnPrintOut(handle, "\n");
    if (pstDev->enAoIf & E_MI_AO_IF_I2S_A)
    {
        pstCfg = &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[0].stExteCfg;
        _MI_AO_IMPL_I2sModeToStr(pstCfg->enMode, szI2sMode);
        _MI_AO_IMPL_I2sFormatToStr(pstCfg->enFormat, szI2sFormat);
        _MI_AO_IMPL_I2sMclkToStr(pstCfg->enMclk, szI2sMclk);
        _MI_AO_IMPL_I2sBitWidthToStr(pstCfg->enBitWidth, szI2sBitWidth);
        DBG_BANNER(handle, '-', "I2S TX %c", 'A');
        handle.OnPrintOut(handle, "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
        handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n", szI2sMode, szI2sMclk, szI2sFormat, pstCfg->bSyncClock, pstCfg->u32TdmSlots, szI2sBitWidth, pstCfg->enSampleRate);
        DBG_BANNER(handle, '-', "-");
    }
    DBG_BANNER(handle, '-', "End AO Dev%d Attr", u8DevId);
    DBG_BANNER(handle, '=', "=");
    return MI_SUCCESS;
}
