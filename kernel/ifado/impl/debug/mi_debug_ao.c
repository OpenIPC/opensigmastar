#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../aio/hal_common/mhal_audio_common.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "../ao/mi_ao_impl_datatype.h"
#include "hal_debug.h"

static MI_S32 _MI_AO_IMPL_DevStatusToStr(_MI_AO_Dev_Status_e enDevStatus, char *statusStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_AudioChannelModeToStr(MI_AO_ChannelMode_e enMode, char *channelModeStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_MiAllIfToStr(MI_AO_If_e enAoIf, char *str, MI_U32 u32StrSize);
static MI_S32 _MI_AO_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AO_GetCompensationTimeUs(MI_AUDIO_SoundMode_e enSoundMode, MI_AUDIO_SampleRate_e enSampleRate);
static MI_S32 _MI_AO_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_AO_BEBUG_ProcSetDpgaVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetIfVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_BOOL _MI_AO_IMPL_CheckSinGenId(MI_U8 u8SinGenId);
static MI_S32 _MI_AO_DEBUG_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetChnMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_BOOL _MI_AO_IMPL_ProcDumpPcmDataCheckParam(MI_U8 argc, MI_U8 **argv);
static MI_BOOL _MI_AO_IMPL_ProcGetDumpEnable(char *enableDump);
static MI_S32 _MI_AO_DEBUG_ProcDumpPcmData(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AO_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_DEBUG_Ao_Init(void);
void MI_DEBUG_Ao_DeInit(void);
static void _MI_AO_DEBUG_PrintI2sTx(MI_SYS_DEBUG_HANDLE_t handle);

_MI_AO_ModRefOpsParam_t **g_pstAoModRefDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astAoDbgFsCmds[] = {
    {"set_dpga_volume", _MI_AO_BEBUG_ProcSetDpgaVolume},
    {"set_inf_volume", _MI_AO_DEBUG_ProcSetIfVolume},
    {"set_dpga_mute", _MI_AO_DEBUG_ProcSetDpgaMute},
    {"set_inf_mute", _MI_AO_DEBUG_ProcSetIfMute},
    {"singen", _MI_AO_DEBUG_ProcSinGen},
    {"set_chn_mode", _MI_AO_DEBUG_ProcSetChnMode},
    {"dump_data", _MI_AO_DEBUG_ProcDumpPcmData},
    {"set_i2s_dynamic_swap", _MI_AO_DEBUG_ProcSetI2sDynamicSwap},
    {"set_i2s_timing", _MI_AO_DEBUG_ProcSetI2sTiming},
    {"help", _MI_AO_DEBUG_OnHelp},
};

static MI_BOOL _MI_AO_IMPL_CheckSinGenId(MI_U8 u8SinGenId)
{
    return u8SinGenId == 0;
}

static MI_BOOL _MI_AO_IMPL_ProcDumpPcmDataCheckParam(MI_U8 argc, MI_U8 **argv)
{
    MI_BOOL stBOOL;
    s32 sts32;
    MI_U8 *str1;

    if (argc == 0x03)
    {
        str1 = argv[2];
        sts32 = CamOsStrlen("ON");
        sts32 = CamOsStrncmp((char *)str1, "ON", sts32 + 1);
        if (sts32 != 0)
        {
            sts32 = CamOsStrlen("on");
            sts32 = CamOsStrncmp((char *)str1, "on", sts32 + 1);
            if (sts32 != 0)
            {
                sts32 = CamOsStrlen("1");
                sts32 = CamOsStrncmp((char *)str1, "1", sts32 + 1);
                if (sts32 != 0)
                {
                    sts32 = CamOsStrlen("OFF");
                    sts32 = CamOsStrncmp((char *)str1, "OFF", sts32 + 1);
                    if (sts32 != 0)
                    {
                        sts32 = CamOsStrlen("off");
                        sts32 = CamOsStrncmp((char *)str1, "off", sts32 + 1);
                        if (sts32 != 0)
                        {
                            sts32 = CamOsStrlen("0");
                            sts32 = CamOsStrncmp((char *)str1, "0", sts32 + 1);
                            return sts32 == 0;
                        }
                    }
                }
            }
        }
        stBOOL = 0x01;
    }
    else
    {
        stBOOL = 0;
    }
    return stBOOL;
}

static MI_BOOL _MI_AO_IMPL_ProcGetDumpEnable(char *enableDump)
{
    s32 sts32;

    sts32 = CamOsStrlen("ON");
    sts32 = CamOsStrncmp(enableDump, "ON", sts32 + 1);
    if (sts32 != 0)
    {
        sts32 = CamOsStrlen("on");
        sts32 = CamOsStrncmp(enableDump, "on", sts32 + 1);
        if (sts32 != 0)
        {
            sts32 = CamOsStrlen("1");
            sts32 = CamOsStrncmp(enableDump, "1", sts32 + 1);
            return sts32 == 0;
        }
    }
    return 0x01;
}

static MI_S32 _MI_AO_DEBUG_ProcDumpPcmData(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL stBOOL;
    MI_S32 stS32;
    _MI_AO_DevImplStatus_t *pVal;
    _MI_AO_DevImplStatus_t *pVal2;
    MI_U8 *pVal3;

    pVal2 = (*g_pstAoModRefDbgParam)->pDevImplStatus;
    pVal = pVal2 + (s16)(u16)u8DevId;
    stBOOL = _MI_AO_IMPL_ProcDumpPcmDataCheckParam(argc, argv);
    if ((stBOOL == 0) || (pVal2[(s16)(u16)u8DevId].eDevStatus == E_MI_AO_STATUS_UNINIT))
    {
        DBG_ERR(1078, "MI AO device %d illegal parameter in dump_data.\n", (u32)u8DevId);
        stS32 = -0x5ffadffd;
    }
    else
    {
        pVal3 = argv[1];
        stBOOL = _MI_AO_IMPL_ProcGetDumpEnable((char *)argv[2]);
        if (stBOOL == 0x01)
        {
            if (pVal->bDumpEnable == 0)
            {
                stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->OpenDumpPcmFile(pVal, (char *)pVal3);
                if (stS32 == 0)
                {
                    pVal->bDumpEnable = 0x01;
                    return 0;
                }
                DBG_ERR(1078, "MI AO device %d illegal parameter in dump_data.\n", (u32)u8DevId);
                return -0x5ffadffd;
            }
        }
        else if (stBOOL == 0)
        {
            if (pVal->bDumpEnable == 0x01)
            {
                (*g_pstAoModRefDbgParam)->pstAoProcfsOps->CloseDumpPcmFile(pVal);
                pVal->bDumpEnable = 0;
            }
            return 0;
        }
        stS32 = 0;
    }
    return stS32;
}

static MI_S32 _MI_AO_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *str;
    mi_sys_ModuleDevProcDbgFsCmd_t *pVal;
    int s32Val;
    MI_U8 *str1;

    pVal = g_astAoDbgFsCmds;
    s32Val = 0;
    do
    {
        if (pVal->fpExecCmd != (void *)0)
        {
            str = pVal->pu8Cmd;
            str1 = *argv;
            sts32 = CamOsStrlen(str);
            sts32 = CamOsStrncmp((char *)str1, str, sts32 + 1);
            if (sts32 == 0)
            {
                pVal->fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val++;
        pVal++;
    } while (s32Val != 10);
    DBG_ERR(1356, "no parsed cmd.\n");
    _MI_AO_DEBUG_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return 0;
}

static MI_S32 _MI_AO_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *pcVal;
    u32 u32Val;
    _MI_AO_IfInfo_t *pVal;
    void *pVal2;
    MI_U8 *pVal3;
    MI_S32 stS32;
    MI_U8 *str1;
    MI_AO_If_e stAOIfe;
    char cVals[100];

    pVal2 = handle.file;
    if (argc == 0x05)
    {
        pVal3 = argv[1];
        str1 = argv[2];
        u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[4], (char **)0, 10);
        handle.OnPrintOut(handle, "ifStr:%s|optionStr:%s|%d|%d\n", pVal3, str1, u32Val, pcVal);
        sts32 = CamOsStrlen("I2S_A");
        sts32 = CamOsStrncmp((char *)pVal3, "I2S_A", sts32 + 1);
        if (sts32 == 0)
        {
            stAOIfe = E_MI_AO_IF_I2S_A;
        }
        else
        {
            sts32 = CamOsStrlen("I2S_B");
            if ((void *)
                    CamOsStrncmp((char *)pVal3, "I2S_B", sts32 + 1) != (void *)0)
            {
                pcVal = "MI AO device %d illegal parameter in set_i2s_timing.\n";
                handle.OnPrintOut(handle, pcVal, (u32)u8DevId);
                return -0x5ffadffd;
            }
            stAOIfe = E_MI_AO_IF_I2S_B;
        }
        stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->GetIfIndex(stAOIfe);
        pVal = *(*g_pstAoModRefDbgParam)->pIfImplInfo + (char)stS32;
        if (pVal->eIfStatus != E_MI_AO_IF_STATUS_UNINIT)
        {
            handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AO_Open, MI_AO_SetI2SConfig)----After open AO device, before set I2S config.\n");
            return -0x5ffadfee;
        }
        stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->I2sIfToI2sSet(stAOIfe);
        if (stS32 != -1)
        {
            sts32 = CamOsStrlen("--pgm");
            sts32 = CamOsStrncmp((char *)str1, "--pgm", sts32 + 1);
            if (sts32 == 0)
            {
                u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                (*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[stS32].stInteCfg.bWsFmt = (MI_BOOL)u32Val;
            }
            else
            {
                sts32 = CamOsStrlen("--width");
                sts32 = CamOsStrncmp((char *)str1, "--width", sts32 + 1);
                if (sts32 == 0)
                {
                    u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                    (*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[stS32].stInteCfg.u8WsWidth = (MI_U8)u32Val;
                }
                else
                {
                    sts32 = CamOsStrlen("--inv_bck");
                    sts32 = CamOsStrncmp((char *)str1, "--inv_bck", sts32 + 1);
                    if (sts32 == 0)
                    {
                        u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                        (*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[stS32].stInteCfg.bBckInv = (MI_BOOL)u32Val;
                    }
                    else
                    {
                        sts32 = CamOsStrlen("--inv_wck");
                        sts32 = CamOsStrncmp((char *)str1, "--inv_wck", sts32 + 1);
                        if (sts32 == 0)
                        {
                            u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                            (*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[stS32].stInteCfg.bWsInv = (MI_BOOL)u32Val;
                        }
                        else
                        {
                            sts32 = CamOsStrlen("--short_ff_mode");
                            if ((void *)
                                    CamOsStrncmp((char *)str1, "--short_ff_mode", sts32 + 1) != (void *)0)
                            {
                                pcVal = "MI AI device %d illegal parameter in set_i2s_timing.\n";
                                handle.OnPrintOut(handle, pcVal, (u32)u8DevId);
                                return -0x5ffadffd;
                            }
                            u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                            (*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[stS32].stInteCfg.u8ShortFF = (MI_U8)u32Val;
                        }
                    }
                }
            }
            u32Val = CamOsStrtoul((char *)argv[4], (char **)0, 10);
            (*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[stS32].stInteCfg.bDetailNeed = (MI_BOOL)u32Val;
            return 0;
        }
        DBG_ERR(1218, "MI AO device can not identify this interface[%d].\n", stAOIfe);
    }
    else
    {
        if (argc == 0x02)
        {
            pVal3 = argv[1];
            sts32 = CamOsStrlen("help");
            if ((void *)
                    CamOsStrncmp((char *)pVal3, "help", sts32 + 1) == (void *)0)
            {
                DBG_BANNER(handle, '-', "-");
                handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AO_Open, MI_AO_SetI2SConfig)----After open AO device, before set I2S config.\nUSAGE:echo set_i2s_timing [If] [--pgm/--width/--inv_bck/--inv_wck/--short_ff_mode] [parameter] [enable] > /proc/mi_modules/mi_ao/mi_ao%d\n", (u32)u8DevId);
                handle.OnPrintOut(handle, "[If] I2S_A/I2S_B\n[parameter] --pgm, 0/1; --width, u8_val; --inv_bck, 0/1; --inv_wck, 0/1; --short_ff_mode, 1/2/3\n[enable] 0/1\nEXAMPLE:echo set_i2s_timing I2S_A --inv_bck 1 1 > /proc/mi_modules/mi_ao/mi_ao0\n");
                CamOsMemset(cVals, 0x2d, 0x62);
                pcVal = (char *)CamOsSnprintf(cVals, 0x62, "-");
                stS32 = 0;
                if (pcVal + -1 < (char *)0x61)
                {
                    cVals[(int)pcVal] = '-';
                    pcVal[(int)(cVals + (0x62 - (int)pcVal) / 2)] = 0;
                    handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
                }
                return stS32;
            }
        }
        pcVal = "MI AO device %d illegal parameter in set_i2s_timing.\n";
        handle.OnPrintOut(handle, pcVal, (u32)u8DevId);
    }
    return -0x5ffadffd;
}

static MI_S32 _MI_AO_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *pcVal;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_AO_If_e stAOIfe;
    MI_U8 *pVal;
    MI_S32 stS32;
    char cVals[100];

    if (argc == 0x06)
    {
        pVal = argv[1];
        u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
        handle.OnPrintOut(handle, "ifStr:%s|bSwap_0_2:%d|bSwap_0_4:%d|bSwap_L_R:%d|bSwap_0_8:%d\n", pVal, u32Val & 0xff, u32Val2 & 0xff, u32Val3 & 0xff, (u32)pcVal & 0xff);
        sts32 = CamOsStrlen("I2S_A");
        sts32 = CamOsStrncmp((char *)pVal, "I2S_A", sts32 + 1);
        if (sts32 == 0)
        {
            stAOIfe = E_MI_AO_IF_I2S_A;
        }
        else
        {
            sts32 = CamOsStrlen("I2S_B");
            if ((void *)
                    CamOsStrncmp((char *)pVal, "I2S_B", sts32 + 1) != (void *)0)
            {
                handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_i2s_dynamic_swap.\n", (u32)u8DevId);
                return -0x5ffadffd;
            }
            stAOIfe = E_MI_AO_IF_I2S_B;
        }
        pcVal = (char *)(*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetI2sTxChSwap(stAOIfe, (MI_BOOL)u32Val, (MI_BOOL)u32Val2, (MI_BOOL)u32Val3, (MI_BOOL)pcVal);
        stS32 = 0;
        if (pcVal != (char *)0)
        {
            handle.OnPrintOut(handle, "MI_AO failed to call MHAL.\n");
            stS32 = -0x5ffadff8;
        }
    }
    else
    {
        if (argc == 0x02)
        {
            pVal = argv[1];
            sts32 = CamOsStrlen("help");
            if ((void *)
                    CamOsStrncmp((char *)pVal, "help", sts32 + 1) == (void *)0)
            {
                DBG_BANNER(handle, '-', "-");
                handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AO_Open, MI_AO_Close)----After open AO device, before close AO device.\nUSAGE:echo set_i2s_dynamic_swap [If] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8] > /proc/mi_modules/mi_ao/mi_ao%d\n[If] I2S_A/I2S_B\n[bSwap_X_X] 0/1\n", (u32)u8DevId);
                handle.OnPrintOut(handle, "EXAMPLE:echo set_i2s_dynamic_swap I2S_A 1 0 0 0 > /proc/mi_modules/mi_ao/mi_ao0\n");
                CamOsMemset(cVals, 0x2d, 0x62);
                pcVal = (char *)CamOsSnprintf(cVals, 0x62, "-");
                stS32 = 0;
                if (pcVal + -1 < (char *)0x61)
                {
                    cVals[(int)pcVal] = '-';
                    pcVal[(int)(cVals + (0x62 - (int)pcVal) / 2)] = 0;
                    handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
                }
                return stS32;
            }
        }
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_i2s_dynamic_swap.\n", (u32)u8DevId);
        stS32 = -0x5ffadffd;
    }
    return stS32;
}

static MI_S32 _MI_AO_DEBUG_ProcSetChnMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_AO_ChannelMode_e stAOChannelModee;
    MI_S32 stS32;
    u32 u32Val;
    _MI_AO_DevImplStatus_t *pVal;
    MI_AUDIO_SoundMode_e stAUDIOSoundModee;
    MS_BOOL bVal;
    MS_BOOL bVal2;

    u32Val = (u32)u8DevId;
    if (argc != 0x02)
    {
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_chn_mode.\n", u32Val);
        return -0x5ffadffd;
    }
    stAOChannelModee = CamOsStrtoul((char *)argv[1], (char **)0, 10);
    if (E_MI_AO_CHANNEL_MODE_ONLY_RIGHT < stAOChannelModee)
    {
        DBG_ERR(970, "The entered enChannelMode is invalid.\n");
        handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_chn_mode.\n", u32Val);
        return -0x5ffadffd;
    }
    pVal = (*g_pstAoModRefDbgParam)->pDevImplStatus;
    stAUDIOSoundModee = pVal[u32Val].stDevAttr.enSoundMode;
    if (stAUDIOSoundModee == E_MI_AUDIO_SOUND_MODE_MONO)
    {
        if (stAOChannelModee == E_MI_AO_CHANNEL_MODE_STEREO)
        {
            DBG_ERR(980, "Channel mode[%d] and sound mode[%d] does not match.\n", stAOChannelModee, pVal[u32Val].stDevAttr.enSoundMode);
            return -0x5ffadffd;
        }
        bVal2 = 1 < stAOChannelModee - E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT;
        bVal = stAOChannelModee - E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT == 2;
    }
    else
    {
        if (stAUDIOSoundModee != E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            DBG_INFO(982, "MhalSetChannelMode u32DevId[%d] enChannelMode[%d].\n", u32Val, stAOChannelModee);
            stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetChannelMode((u16)u8DevId, stAOChannelModee);
            if (stS32 == 0)
            {
                DBG_INFO(991, "MI AO device %d call MhalSetChannelMode successfully, Channel Mode[%d].\n", u32Val, stAOChannelModee);
                pVal[u32Val].stDevAttr.enChannelMode = stAOChannelModee;
                return 0;
            }
            DBG_ERR(986, "MI AO device %d failed to call MhalSetChannelMode, Channel Mode[%d].\n", u32Val, stAOChannelModee);
            return 0;
        }
        if (stAOChannelModee == E_MI_AO_CHANNEL_MODE_DOUBLE_MONO)
        {
            DBG_ERR(980, "Channel mode[%d] and sound mode[%d] does not match.\n", stAOChannelModee, pVal[u32Val].stDevAttr.enSoundMode);
            return -0x5ffadffd;
        }
        bVal2 = stAOChannelModee != E_MI_AO_CHANNEL_MODE_ONLY_LEFT;
        bVal = stAOChannelModee == E_MI_AO_CHANNEL_MODE_ONLY_RIGHT;
    }
    if (bVal2 && !bVal)
    {
        DBG_INFO(982, "MhalSetChannelMode u32DevId[%d] enChannelMode[%d].\n", u32Val, stAOChannelModee);
        stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetChannelMode((u16)u8DevId, stAOChannelModee);
        if (stS32 == 0)
        {
            DBG_INFO(991, "MI AO device %d call MhalSetChannelMode successfully, Channel Mode[%d].\n", u32Val, stAOChannelModee);
            pVal[u32Val].stDevAttr.enChannelMode = stAOChannelModee;
            return 0;
        }
        DBG_ERR(986, "MI AO device %d failed to call MhalSetChannelMode, Channel Mode[%d].\n", u32Val, stAOChannelModee);
        return 0;
    }
    DBG_ERR(980, "Channel mode[%d] and sound mode[%d] does not match.\n", stAOChannelModee, pVal[u32Val].stDevAttr.enSoundMode);
    return -0x5ffadffd;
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
    _MI_AO_ModRefOpsParam_t **pVal;
    MI_AO_If_e stAOIfe;
    u32 u32Val;
    MI_S32 stS32;
    int s32Val;

    if (argc == 0x04)
    {
        stAOIfe = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        if (stAOIfe - E_MI_AO_IF_DAC_AB < 0x20)
        {
            stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->GetIfIndex(stAOIfe);
            s32Val = (int)(char)stS32;
            if (s32Val == -1)
            {
                DBG_ERR(834, "MI AO device can not identify this interface[%d].\n", stAOIfe);
            }
            else
            {
                DBG_INFO(838, "MhalSetIfMute enAoIf[%d] bEnable[%d,%d].\n", stAOIfe, u32Val & 0xff, (u32)MI_SYS_Proc_FuncName() & 0xff);
                stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetIfMute(stAOIfe, (MI_BOOL)u32Val, (MI_BOOL)MI_SYS_Proc_FuncName());
                pVal = g_pstAoModRefDbgParam;
                if (stS32 == 0)
                {
                    (*(*g_pstAoModRefDbgParam)->pIfImplInfo)[s32Val].stMute.bLeftMute = (MI_BOOL)u32Val;
                    (*(*pVal)->pIfImplInfo)[s32Val].stMute.bRightMute = (MI_BOOL)MI_SYS_Proc_FuncName();
                    return 0;
                }
                DBG_ERR(847, "enAoIf[%d] MhalSetIfMute failed.\n", stAOIfe);
            }
        }
    }
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_inf_mute.\n", (u32)u8DevId);
    return -0x5ffadffd;
}

static MI_S32 _MI_AO_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    MI_AO_GainFading_e stAOGainFadinge;
    MI_S32 stS32;
    u32 u32Val3;
    u32 u32Val4;
    _MI_AO_DevImplStatus_t *pVal;
    u32 u32Val5;
    u32 u32Val6;
    MI_AO_GainFading_e stAOGainFadinge2;

    u32Val3 = (u32)u8DevId;
    if (argc == 0x04)
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val4 = u32Val & 0xff;
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val5 = u32Val2 & 0xff;
        stAOGainFadinge = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pVal = (*g_pstAoModRefDbgParam)->pDevImplStatus;
        u32Val6 = 0;
        stAOGainFadinge2 = stAOGainFadinge;
        DBG_INFO(771, "MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u32Val3, 0, u32Val4, stAOGainFadinge);
        stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaMute((u16)u8DevId, 0, (MI_BOOL)u32Val, stAOGainFadinge);
        if (stS32 == 0)
        {
            pVal[u32Val3].astDpgaInfo[0].enFading = stAOGainFadinge;
            pVal[u32Val3].astDpgaInfo[0].bDpgaMute = (MI_BOOL)u32Val;
            u32Val6 = 1;
            stAOGainFadinge2 = stAOGainFadinge;
            DBG_INFO(785, "MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u32Val3, 1, u32Val5, stAOGainFadinge);
            stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaMute((u16)u8DevId, 0x01, (MI_BOOL)u32Val2, stAOGainFadinge);
            if (stS32 == 0)
            {
                pVal[u32Val3].astDpgaInfo[1].enFading = stAOGainFadinge;
                pVal[u32Val3].astDpgaInfo[1].bDpgaMute = (MI_BOOL)u32Val2;
                return 0;
            }
            u32Val4 = u32Val5;
            DBG_ERR(795, "Dev%d MhalDpgaMute failed.\n", u32Val3);
        }
        else
        {
            DBG_ERR(781, "Dev%d MhalDpgaMute failed.\n", u32Val3);
        }
    }
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_dpga_mute.\n", u32Val3);
    return -0x5ffadffd;
}

static MI_S32 _MI_AO_DEBUG_ProcSetIfVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s16 s16Val;
    s16 s16Val2;
    _MI_AO_ModRefOpsParam_t **pVal;
    MI_AO_If_e stAOIfe;
    long stlong;
    MI_S32 stS32;
    int s32Val;

    if (argc == 0x04)
    {
        stAOIfe = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        stlong = CamOsStrtol((char *)argv[2], (char **)0, 10);
        s16Val = (s16)stlong;
        s16Val2 = (s16)(void *)
            CamOsStrtol((char *)argv[3], (char **)0, 10);
        if (stAOIfe - E_MI_AO_IF_DAC_AB < 0x20)
        {
            stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->GetIfIndex(stAOIfe);
            s32Val = (int)(char)stS32;
            if (s32Val == -1)
            {
                DBG_ERR(726, "MI AO device can not identify this interface[%d].\n", stAOIfe);
            }
            else
            {
                DBG_INFO(730, "MhalSetIfGain enAoIf[%d] s16IfGain[%d,%d].\n", stAOIfe, (int)s16Val, (int)s16Val2);
                stS32 = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetIfGain(stAOIfe, s16Val, s16Val2);
                pVal = g_pstAoModRefDbgParam;
                if (stS32 == 0)
                {
                    (*(*g_pstAoModRefDbgParam)->pIfImplInfo)[s32Val].stGain.s16LeftIfGain = s16Val;
                    (*(*pVal)->pIfImplInfo)[s32Val].stGain.s16RightIfGain = s16Val2;
                    return 0;
                }
                DBG_ERR(739, "enAoIf[%d] MhalSetIfGain failed.\n", stAOIfe);
            }
        }
    }
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_inf_gain.\n", (u32)u8DevId);
    return -0x5ffadffd;
}

static MI_S32 _MI_AO_GetCompensationTimeUs(MI_AUDIO_SoundMode_e enSoundMode, MI_AUDIO_SampleRate_e enSampleRate)
{
    return 40 / (enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO ? 1 : 2) * 1000000 / enSampleRate;
}

static MI_S32 _MI_AO_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr, MI_U32 u32StrBufSize)
{
    char *szFmt;

    if (enBitWidth == E_MI_AUDIO_BIT_WIDTH_16)
    {
        szFmt = "16bit";
    }
    else if (enBitWidth == E_MI_AUDIO_BIT_WIDTH_32)
    {
        szFmt = "32bit";
    }
    else
    {
        szFmt = "Unknown";
    }
    CamOsSnprintf(bitWidthStr, 15, szFmt);
    return 0;
}

static MI_S32 _MI_AO_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr, MI_U32 u32StrBufSize)
{
    MI_S32 stS32;

    if (enMclk == E_MI_AUDIO_I2S_MCLK_0)
    {
        CamOsSnprintf(mclkStr, 15, "disable");
        stS32 = 0;
    }
    else
    {
        DBG_ERR(341, "invalid I2s mclk enum value[%d].\n", enMclk);
        stS32 = -0x5ffadffd;
    }
    return stS32;
}

static MI_S32 _MI_AO_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
{
    MI_S32 stS32;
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
        stS32 = 0;
    }
    else
    {
        DBG_ERR(309, "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n", MI_SYS_Proc_FuncName(), 309, enFormat);
        stS32 = -0x5ffadffd;
    }
    return stS32;
}

static MI_S32 _MI_AO_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr, MI_U32 u32StrBufSize)
{
    MI_S32 stS32;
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
        stS32 = 0;
    }
    else
    {
        DBG_ERR(269, "[%s:%d] invalid I2s format enum value[%d], only supports i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n", MI_SYS_Proc_FuncName(), 269, enMode);
        stS32 = -0x5ffadffd;
    }
    return stS32;
}

static MI_S32 _MI_AO_IMPL_MiAllIfToStr(MI_AO_If_e enAoIf, char *str, MI_U32 u32StrSize)
{
    CamOsMemset(str, 0, 0x80);
    if (enAoIf & 1)
    {
        CamOsStrcat(str, "DAC_AB ");
    }
    if (enAoIf & 2)
    {
        CamOsStrcat(str, "DAC_CD ");
    }
    if (enAoIf & 4)
    {
        CamOsStrcat(str, "I2S_A ");
    }
    if (enAoIf & 8)
    {
        CamOsStrcat(str, "I2S_B ");
    }
    if (enAoIf & 0x10)
    {
        CamOsStrcat(str, "ECHO_A ");
    }
    if (enAoIf & 0x20)
    {
        CamOsStrcat(str, "HDMI_A ");
    }
    return 0;
}

static MI_S32 _MI_AO_IMPL_AudioChannelModeToStr(MI_AO_ChannelMode_e enMode, char *channelModeStr, MI_U32 u32StrBufSize)
{
    char *pcVal;

    switch (enMode)
    {
    case E_MI_AO_CHANNEL_MODE_STEREO:
        pcVal = "Stereo";
        break;
    case E_MI_AO_CHANNEL_MODE_DOUBLE_MONO:
        pcVal = "DoubleMono";
        break;
    case E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT:
        pcVal = "DoubleLeft";
        break;
    case E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT:
        pcVal = "DoubleRight";
        break;
    case E_MI_AO_CHANNEL_MODE_EXCHANGE:
        pcVal = "Exchange";
        break;
    case E_MI_AO_CHANNEL_MODE_ONLY_LEFT:
        pcVal = "OnlyLeft";
        break;
    case E_MI_AO_CHANNEL_MODE_ONLY_RIGHT:
        pcVal = "OnlyRight";
        break;
    default:
        return 0;
    }
    CamOsSnprintf(channelModeStr, 0x1f, "%s", pcVal);
    return 0;
}

static MI_S32 _MI_AO_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr, MI_U32 u32StrBufSize)
{
    char *szFmt;

    if (enMode == E_MI_AUDIO_SOUND_MODE_MONO)
    {
        szFmt = "Mono";
    }
    else if (enMode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        szFmt = "Stereo";
    }
    else
    {
        szFmt = "Unknown";
    }
    CamOsSnprintf(soundModeStr, 0x1f, szFmt);
    return 0;
}

static MI_S32 _MI_AO_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
{
    char *szFmt;

    if (enFormat == E_MI_AUDIO_FORMAT_PCM_S16_LE)
    {
        szFmt = "S16_LE";
    }
    else
    {
        szFmt = "invalid";
    }
    CamOsSnprintf(formatStr, 0x1f, szFmt);
    return 0;
}

static MI_S32 _MI_AO_IMPL_DevStatusToStr(_MI_AO_Dev_Status_e enDevStatus, char *statusStr, MI_U32 u32StrBufSize)
{
    char *szFmt;

    if (enDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        szFmt = "uninit";
    }
    else
    {
        if (enDevStatus != E_MI_AO_STATUS_OPENED)
        {
            return 0;
        }
        szFmt = "opened";
    }
    CamOsSnprintf(statusStr, 0x1f, szFmt);
    return 0;
}

void MI_DEBUG_Ao_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1371, "fail to alloc mem.\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = _MI_AO_DEBUG_OnDumpDevAttr;
        pRegFunc->OnExecCmd = _MI_AO_Debug_OnExecCmd;
        pRegFunc->OnDbgHalInit = HAL_AO_Debug_Init;
        pRegFunc->OnDbgHalDeInit = HAL_AO_Debug_Deinit;
        stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_AO, pRegFunc, (void ***)&g_pstAoModRefDbgParam);
        if (stS32 == 0)
        {
            CamOsMemRelease(pRegFunc);
            CamOsPrintf("mi ao debug init success\n");
            return;
        }
        CamOsMemRelease(pRegFunc);
        DBG_ERR(1393, "ao debug ops register fail\n");
    }
    return;
}

void MI_DEBUG_Ao_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AO);
    CamOsPrintf("mi ao debug deinit success.\n");
    return;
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
    if (s16Left < -60 || s16Left > 30 || s16Right < -60 || s16Right > 30)
    {
        goto illegal;
    }
    pstDev = &(*g_pstAoModRefDbgParam)->pDevImplStatus[u8DevId];
    DBG_INFO(662, "MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u8DevId, 0, s16Left, enFading);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaGain(u8DevId, 0, s16Left, enFading) != MI_SUCCESS)
    {
        DBG_ERR(672, "Dev%d MhalDpgaGain failed.\n", u8DevId);
        goto illegal;
    }
    pstDev->astDpgaInfo[0].s16DpgaGain = s16Left;
    pstDev->astDpgaInfo[0].enFading = enFading;
    DBG_INFO(676, "MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u8DevId, 1, s16Right, enFading);
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaGain(u8DevId, 1, s16Right, enFading) != MI_SUCCESS)
    {
        DBG_ERR(686, "Dev%d MhalDpgaGain failed.\n", u8DevId);
        goto illegal;
    }
    pstDev->astDpgaInfo[1].s16DpgaGain = s16Right;
    pstDev->astDpgaInfo[1].enFading = enFading;
    return MI_SUCCESS;

illegal:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_dpga_gain.\n", u8DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static void _MI_AO_DEBUG_PrintI2sTx(MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_AUDIO_I2sConfig_t *pstCfg = &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[0].stExteCfg;
    char szMode[16] = {0};
    char szMclk[16] = {0};
    char szFormat[16] = {0};
    char szBitWidth[16] = {0};

    _MI_AO_IMPL_I2sModeToStr(pstCfg->enMode, szMode, sizeof(szMode));
    _MI_AO_IMPL_I2sFormatToStr(pstCfg->enFormat, szFormat, sizeof(szFormat));
    _MI_AO_IMPL_I2sMclkToStr(pstCfg->enMclk, szMclk, sizeof(szMclk));
    _MI_AO_IMPL_I2sBitWidthToStr(pstCfg->enBitWidth, szBitWidth, sizeof(szBitWidth));
    DBG_BANNER(handle, '-', "I2S TX %c", 'A');
    handle.OnPrintOut(handle, "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
    handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n", szMode, szMclk, szFormat, pstCfg->bSyncClock, pstCfg->u32TdmSlots, szBitWidth, pstCfg->enSampleRate);
    DBG_BANNER(handle, '-', "-");
}

static MI_S32 _MI_AO_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    static const MI_AO_If_e aenIf[] = {E_MI_AO_IF_DAC_AB, E_MI_AO_IF_DAC_CD, E_MI_AO_IF_I2S_A, E_MI_AO_IF_I2S_B, E_MI_AO_IF_ECHO_A, E_MI_AO_IF_HDMI_A};
    _MI_AO_ModRefOps_t *pstOps = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    _MI_AO_IfInfo_t *pstIf;
    MI_U16 u16DmaStatus = 0;
    MI_U16 u16DmaState = 0;
    MI_U32 u32BusySize = 0;
    MI_U32 u32FreeSize;
    MI_S64 s64XrunUs;
    char szStatus[32] = {0};
    char szFormat[32] = {0};
    char szMode[32] = {0};
    char szChnMode[32] = {0};
    char szIf[128] = {0};
    char szLeftIf[128] = {0};
    char szRightIf[128] = {0};
    int i;

    if (!pUsrData)
    {
        DBG_ERR(488, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    _MI_AO_IMPL_DevStatusToStr(pstDev->eDevStatus, szStatus, sizeof(szStatus));
    _MI_AO_IMPL_AudioFormatToStr(pstDev->stDevAttr.enFormat, szFormat, sizeof(szFormat));
    _MI_AO_IMPL_AudioSoundModeToStr(pstDev->stDevAttr.enSoundMode, szMode, sizeof(szMode));
    _MI_AO_IMPL_AudioChannelModeToStr(pstDev->stDevAttr.enChannelMode, szChnMode, sizeof(szChnMode));
    pstOps->MhalGetCurrDataLen(u8DevId, &u32BusySize);
    pstOps->MhalGetDmaStatus(u8DevId, &u16DmaStatus, &u16DmaState);
    u32FreeSize = pstDev->stDmaBufInfo.u32BufSize - u32BusySize;
    s64XrunUs = pstDev->u64LastStart2XrunUs;
    if (s64XrunUs != 0)
    {
        s64XrunUs += _MI_AO_GetCompensationTimeUs(pstDev->stDevAttr.enSoundMode, pstDev->stDevAttr.enSampleRate);
    }
    DBG_BANNER(handle, '=', "MI AO Dev%d Info", u8DevId);
    DBG_BANNER(handle, '-', "Start AO Dev%d Attr", u8DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  PeriodSize  ChannelMode  MixerSampleRate\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-10d  %-11s  %-15d\n\n", szStatus, szFormat, szMode, pstDev->stDevAttr.enSampleRate, pstDev->stDevAttr.u32PeriodSize, szChnMode, pstDev->stDevAttr.enMixerSampleRate);
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize  DmaStatus  DmaState  bStart  bPause  FrmCnt\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d  %-10d  %-9d  %-6d  %-6d  %-lld\n\n", pstDev->stDmaBufInfo.u32BufSize, u32BusySize, u32FreeSize, pstDev->stTmpBufInfo.u32BufSize, u16DmaStatus, u16DmaState, pstDev->bStartDma, pstDev->bPauseDma, pstDev->u64WriteTotalFrmCnt);
    handle.OnPrintOut(handle, "bXrun  XrunIsrCnt  LastStart2XrunUs  LastStart2XrunBytes  LastAppWriteSize\n");
    handle.OnPrintOut(handle, "%-5d  %-10d  %-16lld  %-19lld  %-16d\n\n", pstDev->bXrun, CamOsAtomicRead(&pstDev->u32XrunIsrCnt), s64XrunUs, pstDev->u64LastStart2XrunBytes, pstDev->u32LastAppWriteSize);
    handle.OnPrintOut(handle, "DpgaGain    DpgaMute\n");
    handle.OnPrintOut(handle, "(%-4d,%-4d) (%d,%d)\n\n", pstDev->astDpgaInfo[0].s16DpgaGain, pstDev->astDpgaInfo[1].s16DpgaGain, pstDev->astDpgaInfo[0].bDpgaMute, pstDev->astDpgaInfo[1].bDpgaMute);
    _MI_AO_IMPL_MiAllIfToStr(pstDev->enAoIf, szIf, sizeof(szIf));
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
        _MI_AO_DEBUG_PrintI2sTx(handle);
    }
    DBG_BANNER(handle, '-', "End AO Dev%d Attr", u8DevId);
    DBG_BANNER(handle, '=', "=");
    return MI_SUCCESS;
}
