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
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "../ai/mi_ai_impl_datatype.h"
#include "hal_debug.h"

static MI_S32 _MI_AI_IMPL_DevStatusToStr(_MI_AI_Dev_Status_e enDevStatus, char *statusStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr, MI_U32 u32StrBufSize);
static MI_S32 _MI_AI_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetIfGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_BOOL _MI_AI_IMPL_ProcSetDpgaGainCheckParam(MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetDpgaGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_BOOL _MI_AI_IMPL_CheckSinGenId(MI_U8 u8SinGenId);
static MI_BOOL _MI_AI_IMPL_FindIf(MI_AI_If_e enAiIf, MI_AUDIO_DEV *const pDevId);
static MI_AUDIO_SampleRate_e _MI_AI_IMPL_GetDevSampleRateFromSinGenId(MI_U8 u8SinGenId);
static MI_S32 _MI_AI_DEBUG_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_BOOL _MI_AI_IMPL_ProcDumpMiChnCheckParam(MI_U8 argc, MI_U8 **argv, const void *const pUsrData);
static MI_BOOL _MI_AI_IMPL_ProcGetDumpEnable(const char *const enableDump);
static MI_S32 _MI_AI_DEBUG_ProcDumpMiChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_BOOL _MI_AI_IMPL_ProcDumpMhalChnCheckParam(MI_U8 argc, MI_U8 **argv);
static MI_S32 _MI_AI_DEBUG_ProcDumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_DEBUG_ProcSetDmicShareI2sClk(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_AI_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_DEBUG_Ai_Init(void);
void MI_DEBUG_Ai_DeInit(void);
static void _MI_AI_DEBUG_PrintI2sRx(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Set);

_MI_AI_ModRefOpsParam_t **g_pstAiModRefDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astAiDbgFsCmds[] = {
    {"set_inf_gain", _MI_AI_DEBUG_ProcSetIfGain},
    {"set_inf_mute", _MI_AI_DEBUG_ProcSetIfMute},
    {"set_dpga_gain", _MI_AI_DEBUG_ProcSetDpgaGain},
    {"set_dpga_mute", _MI_AI_DEBUG_ProcSetDpgaMute},
    {"singen", _MI_AI_DEBUG_ProcSinGen},
    {"dump_mi_chn", _MI_AI_DEBUG_ProcDumpMiChn},
    {"dump_mhal_chn", _MI_AI_DEBUG_ProcDumpMhalChn},
    {"set_i2s_dynamic_swap", _MI_AI_DEBUG_ProcSetI2sDynamicSwap},
    {"set_i2s_timing", _MI_AI_DEBUG_ProcSetI2sTiming},
    {"set_dmic_share_i2s_clk", _MI_AI_DEBUG_ProcSetDmicShareI2sClk},
    {"help", _MI_AI_DEBUG_OnHelp},
};

static MI_BOOL _MI_AI_IMPL_CheckSinGenId(MI_U8 u8SinGenId)
{
    return u8SinGenId == 0;
}

static MI_BOOL _MI_AI_IMPL_FindIf(MI_AI_If_e enAiIf, MI_AUDIO_DEV *const pDevId)
{
    MI_BOOL stBOOL;
    int s32Val;
    MI_AI_If_e *pVal;
    MI_AI_If_e *pVal2;

    s32Val = 0;
    stBOOL = 0;
    do
    {
        pVal = (*g_pstAiModRefDbgParam)->pDevImplStatus->aenAiIfs + s32Val * 0xf4;
        do
        {
            pVal2 = pVal + 1;
            if (*pVal == enAiIf)
            {
                stBOOL = 0x01;
                *pDevId = s32Val;
                break;
            }
            pVal = pVal2;
        } while (pVal2 != (*g_pstAiModRefDbgParam)->pDevImplStatus->aenAiIfs + s32Val * 0xf4 + 4);
        s32Val++;
        if (s32Val == 9)
        {
            return stBOOL;
        }
    } while (true);
}

static MI_BOOL _MI_AI_IMPL_ProcDumpMhalChnCheckParam(MI_U8 argc, MI_U8 **argv)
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

static MI_BOOL _MI_AI_IMPL_ProcGetDumpEnable(const char *const enableDump)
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

static MI_BOOL _MI_AI_IMPL_ProcDumpMiChnCheckParam(MI_U8 argc, MI_U8 **argv, const void *const pUsrData)
{
    MI_BOOL stBOOL;
    u32 u32Val;
    s32 sts32;
    MI_U8 *str1;

    if ((argc == 0x04) && (u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10), (u32Val & 0xff) < (u32) * (u8 *)((int)pUsrData + 0x301)))
    {
        str1 = argv[3];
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
    u32 u32Val;
    u32 u32Val2;
    MI_S32 stS32;
    u32 u32Val3;
    int s32Val;
    u32 u32Val4;
    u32 u32Val5;
    u32 u32Val6;

    u32Val3 = (u32)u8DevId;
    if (argc == 0x04)
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val4 = u32Val & 0xff;
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val6 = u32Val2 & 0xff;
        u32Val5 = (u32)(void *)
                      CamOsStrtoul((char *)argv[3], (char **)0, 10) &
                  0xff;
        if (u32Val4 < *(u8 *)((int)pUsrData + 0x301))
        {
            if ((u32Val6 < ((u32)(void *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(*(MI_AUDIO_SoundMode_e *)((int)pUsrData + 8)) & 0xff)) && (*(int *)pUsrData - 2U < 2))
            {
                s32Val = u32Val4 * ((u32)(void *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(*(MI_AUDIO_SoundMode_e *)((int)pUsrData + 8)) & 0xff) + u32Val6;
                DBG_INFO(876, "MhalDpgaMute u32DevId[%d] u8ChId[%d] bEnable[%d].\n", u32Val3, s32Val, u32Val5);
                stS32 = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaMute((u16)u8DevId, (char)u32Val * (char)(void *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(*(MI_AUDIO_SoundMode_e *)((int)pUsrData + 8)) + (char)u32Val2, (MI_BOOL)(void *)CamOsStrtoul((char *)argv[3], (char **)0, 10));
                if (stS32 == 0)
                {
                    *(MI_BOOL *)((int)pUsrData + u32Val6 + u32Val4 * 0x58 + 0x30) = (MI_BOOL)(void *)
                        CamOsStrtoul((char *)argv[3], (char **)0, 10);
                    return 0;
                }
                DBG_ERR(886, "Dev%d Chn%d MhalDpgaMute failed.\n", u32Val3, s32Val);
                handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga mute.\n", u32Val3, u32Val4, u32Val6);
                return 0;
            }
        }
    }
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_mute.\n", u32Val3);
    return -0x5ffbdffd;
}

static MI_S32 _MI_AI_DEBUG_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_ModRefOpsParam_t **pVal;
    u32 u32Val;
    u32 u32Val2;
    MI_S32 stS32;
    MI_AI_If_e stAIIfe;
    u32 u32Val3;
    u32 u32Val4;

    if ((argc == 0x04) && (((u32)((void *)CamOsStrtoul((char *)argv[1], (char **)0, 10) + -1) & 0xff) < 0x27))
    {
        stAIIfe = (u32)(void *)CamOsStrtoul((char *)argv[1], (char **)0, 10) & 0xff;
        u32Val = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val4 = u32Val & 0xff;
        u32Val2 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        u32Val3 = u32Val2 & 0xff;
        DBG_INFO(691, "MhalSetIfMute enAiIf[%d] s16LeftIfGain[%d] s16RightIfGain[%d].\n", stAIIfe, u32Val4, u32Val3);
        stS32 = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetIfMute(stAIIfe, (MI_BOOL)u32Val, (MI_BOOL)u32Val2);
        pVal = g_pstAiModRefDbgParam;
        if (stS32 == 0)
        {
            (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[stAIIfe].stMute.bLeftMute = (MI_BOOL)u32Val;
            (*(*pVal)->pIfImplInfo)[stAIIfe].stMute.bRightMute = (MI_BOOL)u32Val2;
            stS32 = 0;
        }
        else
        {
            DBG_ERR(701, "If[%d] MhalSetIfMute failed.\n", stAIIfe);
            handle.OnPrintOut(handle, "MI AI device %d failed to set inf mute.\n", (u32)u8DevId);
            stS32 = 0;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_inf_mute.\n", (u32)u8DevId);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

static MI_S32 _MI_AI_DEBUG_ProcSetDmicShareI2sClk(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char *pcVal;
    s32 sts32;
    MI_S32 stS32;
    u32 u32Val;
    MI_U8 *str1;
    char cVals[100];

    if (argc == 0x02)
    {
        pcVal = (char *)CamOsStrtoul((char *)argv[1], (char **)0, 10);
        handle.OnPrintOut(handle, "bDmicShareI2sClk:%d\n", pcVal);
        str1 = argv[1];
        sts32 = CamOsStrlen("help");
        sts32 = CamOsStrncmp((char *)str1, "help", sts32 + 1);
        if ((sts32 == 0) || (*(int *)pUsrData != 1))
        {
            DBG_BANNER(handle, '-', "-");
            handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_AttachIf)\nUSAGE:echo set_dmic_share_i2s_clk [bShareClk] > /proc/mi_modules/mi_ai/mi_ai%d\n[bShareClk] 0/1\nEXAMPLE:echo set_dmic_share_i2s_clk 1 > /proc/mi_modules/mi_ai/mi_ai0\n", (u32)u8DevId);
            DBG_BANNER(handle, '-', "-");
            return 0;
        }
        sts32 = CamOsStrlen("1");
        if ((void *)
                CamOsStrncmp((char *)str1, "1", sts32 + 1) == (void *)0)
        {
            u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
            stS32 = 0;
            if ((void *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetDmicShareI2sClk((MI_BOOL)u32Val) == (void *)0)
            {
                return stS32;
            }
            handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        }
    }
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dmic_share_i2s_clk.\n", (u32)u8DevId);
    return -0x5ffbdffd;
}

static MI_S32 _MI_AI_DEBUG_ProcSetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *pcVal;
    u32 u32Val;
    MI_S32 stS32;
    void *pVal;
    _MI_AI_IMPL_IfStatus_e stMIAIIMPLIfStatuse;
    MI_U8 *pVal2;
    MI_AI_If_e stAIIfe;
    MI_S32 stS322;
    MI_U8 *str1;
    MI_U8 *str1_00;
    char cVals[100];

    pVal = handle.file;
    if (argc == 0x05)
    {
        str1 = argv[1];
        str1_00 = argv[2];
        u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[4], (char **)0, 10);
        pVal2 = str1_00;
        handle.OnPrintOut(handle, "ifStr:%s|optionStr:%s|%d|%d\n", str1, str1_00, u32Val, pcVal);
        sts32 = CamOsStrlen("I2S_A");
        sts32 = CamOsStrncmp((char *)str1, "I2S_A", sts32 + 1);
        stAIIfe = E_MI_AI_IF_I2S_A_01;
        if (sts32 != 0)
        {
            sts32 = CamOsStrlen("I2S_B");
            sts32 = CamOsStrncmp((char *)str1, "I2S_B", sts32 + 1);
            if (sts32 == 0)
            {
                stAIIfe = E_MI_AI_IF_I2S_B_01;
            }
            else
            {
                sts32 = CamOsStrlen("I2S_C");
                sts32 = CamOsStrncmp((char *)str1, "I2S_C", sts32 + 1);
                if (sts32 == 0)
                {
                    stAIIfe = E_MI_AI_IF_I2S_C_01;
                }
                else
                {
                    sts32 = CamOsStrlen("I2S_D");
                    if ((void *)
                            CamOsStrncmp((char *)str1, "I2S_D", sts32 + 1) != (void *)0)
                        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_timing.\n", (u32)u8DevId);
                    return -0x5ffbdffd;
                    stAIIfe = E_MI_AI_IF_I2S_D_01;
                }
            }
        }
        stMIAIIMPLIfStatuse = (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[stAIIfe].eIfStatus;
        if (stMIAIIMPLIfStatuse != E_MI_AI_IF_STATUS_UNINIT)
        {
            handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_SetI2SConfig)----After open AI device, before set I2S config.\n");
            return -0x5ffbdfee;
        }
        stS32 = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->I2sIfToI2sSet(stAIIfe);
        if (stS32 != -1)
        {
            sts32 = CamOsStrlen("--pgm");
            sts32 = CamOsStrncmp((char *)str1_00, "--pgm", sts32 + 1);
            if (sts32 == 0)
            {
                u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                (*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[stS32].stInteCfg.bWsFmt = (MI_BOOL)u32Val;
            }
            else
            {
                sts32 = CamOsStrlen("--width");
                sts32 = CamOsStrncmp((char *)str1_00, "--width", sts32 + 1);
                if (sts32 == 0)
                {
                    u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                    (*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[stS32].stInteCfg.u8WsWidth = (MI_U8)u32Val;
                }
                else
                {
                    sts32 = CamOsStrlen("--inv_bck");
                    sts32 = CamOsStrncmp((char *)str1_00, "--inv_bck", sts32 + 1);
                    if (sts32 == 0)
                    {
                        u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                        (*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[stS32].stInteCfg.bBckInv = (MI_BOOL)u32Val;
                    }
                    else
                    {
                        sts32 = CamOsStrlen("--inv_wck");
                        sts32 = CamOsStrncmp((char *)str1_00, "--inv_wck", sts32 + 1);
                        if (sts32 == 0)
                        {
                            u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                            (*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[stS32].stInteCfg.bWsInv = (MI_BOOL)u32Val;
                        }
                        else
                        {
                            sts32 = CamOsStrlen("--short_ff_mode");
                            if ((void *)
                                    CamOsStrncmp((char *)str1_00, "--short_ff_mode", sts32 + 1) != (void *)0)
                                handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_timing.\n", (u32)u8DevId);
                            return -0x5ffbdffd;
                            u32Val = CamOsStrtoul((char *)argv[3], (char **)0, 10);
                            (*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[stS32].stInteCfg.u8ShortFF = (MI_U8)u32Val;
                        }
                    }
                }
            }
            stS322 = 0;
            u32Val = CamOsStrtoul((char *)argv[4], (char **)0, 10);
            (*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[stS32].stInteCfg.bDetailNeed = (MI_BOOL)u32Val;
            return stS322;
        }
        DBG_ERR(1437, "MI AI device can not identify this interface[%d].\n", stAIIfe);
    }
    else
    {
        if (argc == 0x02)
        {
            pVal2 = argv[1];
            sts32 = CamOsStrlen("help");
            if ((void *)
                    CamOsStrncmp((char *)pVal2, "help", sts32 + 1) == (void *)0)
            {
                DBG_BANNER(handle, '-', "-");
                handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_SetI2SConfig)----After open AI device, before set I2S config.\nUSAGE:echo set_i2s_timing [If] [--pgm/--width/--inv_bck/--inv_wck/--short_ff_mode] [parameter] [enable] > /proc/mi_modules/mi_ai/mi_ai%d\n", (u32)u8DevId);
                handle.OnPrintOut(handle, "[If] I2S_A/I2S_B/I2S_C/I2S_D\n[parameter] --pgm, 0/1; --width, u8_val; --inv_bck, 0/1; --inv_wck, 0/1; --short_ff_mode, 1/2/3\n[enable] 0/1\nEXAMPLE:echo set_i2s_timing I2S_A --inv_bck 1 1 > /proc/mi_modules/mi_ai/mi_ai0\n");
                CamOsMemset(cVals, 0x2d, 0x62);
                pcVal = (char *)CamOsSnprintf(cVals, 0x62, "-");
                stS322 = 0;
                if (pcVal + -1 < (char *)0x61)
                {
                    cVals[(int)pcVal] = '-';
                    pcVal[(int)(cVals + (0x62 - (int)pcVal) / 2)] = 0;
                    handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
                }
                return stS322;
            }
        }
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_timing.\n", (u32)u8DevId);
    }
    return -0x5ffbdffd;
}

static MI_S32 _MI_AI_DEBUG_ProcSetI2sDynamicSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *pcVal;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_AI_If_e stAIIfe;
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
            stAIIfe = E_MI_AI_IF_I2S_A_01;
        }
        else
        {
            sts32 = CamOsStrlen("I2S_B");
            sts32 = CamOsStrncmp((char *)pVal, "I2S_B", sts32 + 1);
            if (sts32 == 0)
            {
                stAIIfe = E_MI_AI_IF_I2S_B_01;
            }
            else
            {
                sts32 = CamOsStrlen("I2S_C");
                sts32 = CamOsStrncmp((char *)pVal, "I2S_C", sts32 + 1);
                if (sts32 == 0)
                {
                    stAIIfe = E_MI_AI_IF_I2S_C_01;
                }
                else
                {
                    sts32 = CamOsStrlen("I2S_D");
                    if ((void *)
                            CamOsStrncmp((char *)pVal, "I2S_D", sts32 + 1) != (void *)0)
                        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_dynamic_swap.\n", (u32)u8DevId);
                    return -0x5ffbdffd;
                    stAIIfe = E_MI_AI_IF_I2S_D_01;
                }
            }
        }
        pcVal = (char *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetI2sRxChSwap(stAIIfe, (MI_BOOL)u32Val, (MI_BOOL)u32Val2, (MI_BOOL)u32Val3, (MI_BOOL)pcVal);
        stS32 = 0;
        if (pcVal != (char *)0)
        {
            handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
            stS32 = -0x5ffbdff8;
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
                handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_Close)----After open AI device, before close AI device.\nUSAGE:echo set_i2s_dynamic_swap [If] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8] > /proc/mi_modules/mi_ai/mi_ai%d\n[If] I2S_A/I2S_B/I2S_C/I2S_D\n[bSwap_X_X] 0/1\n", (u32)u8DevId);
                handle.OnPrintOut(handle, "EXAMPLE:echo set_i2s_dynamic_swap I2S_A 1 0 0 0 > /proc/mi_modules/mi_ai/mi_ai0\n");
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
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_i2s_dynamic_swap.\n", (u32)u8DevId);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

static MI_S32 _MI_AI_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *str;
    mi_sys_ModuleDevProcDbgFsCmd_t *pVal;
    int s32Val;
    MI_U8 *str1;

    pVal = g_astAiDbgFsCmds;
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
    MI_BOOL stBOOL;
    CamOsRwsem_t *ptRwsem;
    MI_U8 *pVal;
    u32 u32Val;

    ptRwsem = (CamOsRwsem_t *)((int)pUsrData + 0x3bc);
    u32Val = (u32)u8DevId;
    stBOOL = _MI_AI_IMPL_ProcDumpMhalChnCheckParam(argc, argv);
    if ((stBOOL == 0) || (1 < *(int *)pUsrData - 2U))
    {
        CamOsRwsemUpWrite(ptRwsem);
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mhal_chn.\n", (u32)u8DevId);
        return -0x5ffbdffd;
    }
    pVal = argv[1];
    stBOOL = _MI_AI_IMPL_ProcGetDumpEnable((char *)argv[2]);
    CamOsRwsemDownWrite(ptRwsem);
    if (stBOOL == 0x01)
    {
        if (*(char *)((int)pUsrData + 0x398) != 0)
        {
            CamOsRwsemUpWrite(ptRwsem);
            return 0;
        }
        if ((void *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->OpenAllDumpMhalChnFile(pUsrData, (char *)pVal) != (void *)0)
        {
            CamOsRwsemUpWrite(ptRwsem);
            handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mhal_chn.\n", (u32)u8DevId);
            return -0x5ffbdffd;
        }
    }
    else
    {
        if ((stBOOL != 0) || (*(char *)((int)pUsrData + 0x398) != 0x01))
        {
            CamOsRwsemUpWrite(ptRwsem);
            return 0;
        }
        (*g_pstAiModRefDbgParam)->pstAiProcfsOps->CloseAllDumpMhalChnFile(pUsrData);
    }
    *(MI_BOOL *)((int)pUsrData + 0x398) = stBOOL;
    CamOsRwsemUpWrite(ptRwsem);
    return 0;
}

static MI_S32 _MI_AI_DEBUG_ProcDumpMiChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL stBOOL;
    u32 u32Val;
    void *pVal;
    CamOsRwsem_t *ptRwsem;
    MI_U8 *pVal2;
    u32 u32Val2;

    ptRwsem = (CamOsRwsem_t *)((int)pUsrData + 0x3c0);
    u32Val2 = (u32)u8DevId;
    stBOOL = _MI_AI_IMPL_ProcDumpMiChnCheckParam(argc, argv, pUsrData);
    if ((stBOOL == 0) || (1 < *(int *)pUsrData - 2U))
    {
        CamOsRwsemUpWrite(ptRwsem);
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mi_chn.\n", (u32)u8DevId);
        return -0x5ffbdffd;
    }
    u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
    pVal2 = argv[2];
    stBOOL = _MI_AI_IMPL_ProcGetDumpEnable((char *)argv[3]);
    CamOsRwsemDownWrite(ptRwsem);
    if (stBOOL == 0x01)
    {
        pVal = (void *)((u32Val & 0xff) * 0x58 + (int)pUsrData);
        if (*(char *)((int)pVal + 0x48) != 0)
        {
            CamOsRwsemUpWrite(ptRwsem);
            return 0;
        }
        if ((void *)(*g_pstAiModRefDbgParam)->pstAiProcfsOps->OpenDumpMiChnFile(pUsrData, (MI_S8)u32Val, (char *)pVal2) != (void *)0)
        {
            CamOsRwsemUpWrite(ptRwsem);
            handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mi_chn.\n", (u32)u8DevId);
            return -0x5ffbdffd;
        }
    }
    else
    {
        if ((stBOOL != 0) || (pVal = (void *)((u32Val & 0xff) * 0x58 + (int)pUsrData), *(char *)((int)pVal + 0x48) != 0x01))
        {
            CamOsRwsemUpWrite(ptRwsem);
            return 0;
        }
        (*g_pstAiModRefDbgParam)->pstAiProcfsOps->CloseDumpMiChnFile(pUsrData, (MI_S8)u32Val);
    }
    *(MI_BOOL *)((int)pVal + 0x48) = stBOOL;
    CamOsRwsemUpWrite(ptRwsem);
    return 0;
}

static MI_BOOL _MI_AI_IMPL_ProcSetDpgaGainCheckParam(MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    long stlong;
    MI_U32 stU32;

    if (argc == 0x04)
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        stlong = CamOsStrtol((char *)argv[3], (char **)0, 10);
        stU32 = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(*(MI_AUDIO_SoundMode_e *)((int)pUsrData + 8));
        if (((u32Val & 0xff) == 0xff) || (((u32Val2 & 0xff) < (stU32 & 0xff) && ((u32Val & 0xff) < (u32) * (u8 *)((int)pUsrData + 0x301)))))
        {
            return (stlong + 0x3cU & 0xffff) < 0x5b;
        }
    }
    return 0;
}

static MI_S32 _MI_AI_DEBUG_ProcSetDpgaGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    _MI_AI_ModRefOps_t *pstOps;
    MI_U8 u8ChnGrp;
    MI_U8 u8ChnIdx;
    MI_U8 u8Chn;
    MI_S16 s16Gain;
    MI_U8 i;

    if (!_MI_AI_IMPL_ProcSetDpgaGainCheckParam(argc, argv, pUsrData) || (pstDev->eDevStatus != E_MI_AI_STATUS_ATTACHED && pstDev->eDevStatus != E_MI_AI_STATUS_STARTED))
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_gain.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    u8ChnGrp = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8ChnIdx = CamOsStrtoul((char *)argv[2], NULL, 10);
    s16Gain = CamOsStrtol((char *)argv[3], NULL, 10);
    pstOps = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    if (u8ChnGrp != 0xff)
    {
        u8Chn = u8ChnGrp * pstOps->SoundModeToChannelCount(pstDev->stDevAttr.enSoundMode) + u8ChnIdx;
        DBG_INFO(774, "MhalDpgaGain u32DevId[%d] u8ChId[%d] s16Gain[%d].\n", u8DevId, u8Chn, s16Gain);
        if (pstOps->MhalDpgaGain(u8DevId, u8Chn, s16Gain) != MI_SUCCESS)
        {
            DBG_ERR(784, "Dev%d Chn%d MhalDpgaGain failed.\n", u8DevId, u8Chn);
            handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga gain.\n", u8DevId, u8ChnGrp, u8ChnIdx);
            return MI_SUCCESS;
        }
        pstDev->astChnGrpImplStatus[u8ChnGrp].as16DpgaGain[u8ChnIdx] = s16Gain;
        return MI_SUCCESS;
    }
    for (i = 0; i < 4 && pstDev->aenAiIfs[i] != E_MI_AI_IF_ECHO_A; i++)
    {
    }
    if (u8ChnIdx >= 2)
    {
        handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_gain.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    u8Chn = (i < 4 ? i * 2 : 0) + u8ChnIdx;
    DBG_INFO(815, "MhalDpgaGain u32DevId[%d] u8ChId[%d] s16Gain[%d].\n", u8DevId, u8Chn, s16Gain);
    if (pstOps->MhalDpgaGain(u8DevId, u8Chn, s16Gain) != MI_SUCCESS)
    {
        DBG_ERR(825, "Dev%d Chn%d MhalDpgaGain failed.\n", u8DevId, u8Chn);
        handle.OnPrintOut(handle, "MI AI device %d failed to set echo dpga gain.\n", u8DevId);
        return MI_SUCCESS;
    }
    pstDev->as16EchoDpgaGain[u8ChnIdx] = s16Gain;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr, MI_U32 u32StrBufSize)
{
    MI_S32 stS32;
    char *szFmt;

    if (enBitWidth < 2)
    {
        if (enBitWidth == E_MI_AUDIO_BIT_WIDTH_32)
        {
            szFmt = "32bit";
        }
        else
        {
            szFmt = "16bit";
        }
        CamOsSnprintf(bitWidthStr, 15, szFmt);
        stS32 = 0;
    }
    else
    {
        DBG_ERR(353, "[%s:%d] invalid I2s bit width enum value[%d], only support 16/32bit.\n", MI_SYS_Proc_FuncName(), 353, enBitWidth);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

static MI_S32 _MI_AI_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr, MI_U32 u32StrBufSize)
{
    MI_S32 stS32;

    if (enMclk == E_MI_AUDIO_I2S_MCLK_0)
    {
        CamOsSnprintf(mclkStr, 15, "disable");
        stS32 = 0;
    }
    else
    {
        DBG_ERR(274, "invalid I2s mclk enum value[%d].\n", enMclk);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

static MI_S32 _MI_AI_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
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
        DBG_ERR(242, "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n", MI_SYS_Proc_FuncName(), 242, enFormat);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

static MI_S32 _MI_AI_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr, MI_U32 u32StrBufSize)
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
        DBG_ERR(202, "[%s:%d] invalid I2s format enum value[%d], only supports i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n", MI_SYS_Proc_FuncName(), 202, enMode);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

static MI_S32 _MI_AI_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr, MI_U32 u32StrBufSize)
{
    char *szFmt;

    if (enMode - E_MI_AUDIO_SOUND_MODE_MONO < 2)
    {
        if (enMode == E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            szFmt = "Stereo";
        }
        else
        {
            szFmt = "Mono";
        }
    }
    else
    {
        if (enMode != E_MI_AUDIO_SOUND_MODE_4CH)
        {
            DBG_ERR(136, "invalid sound mode[%d].\n", enMode);
            return -0x5ffbdffd;
        }
        szFmt = "4Ch";
    }
    CamOsSnprintf(soundModeStr, 0x1f, szFmt);
    return 0;
}

static MI_S32 _MI_AI_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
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

static MI_S32 _MI_AI_IMPL_DevStatusToStr(_MI_AI_Dev_Status_e enDevStatus, char *statusStr, MI_U32 u32StrBufSize)
{
    MI_S32 stS32;
    char *szFmt;

    if (enDevStatus < 4)
    {
        if (enDevStatus == E_MI_AI_STATUS_ATTACHED)
        {
            szFmt = "attached";
        }
        else if (enDevStatus == E_MI_AI_STATUS_STARTED)
        {
            szFmt = "started";
        }
        else if (enDevStatus == E_MI_AI_STATUS_OPENED)
        {
            szFmt = "opened";
        }
        else
        {
            szFmt = "uninit";
        }
        CamOsSnprintf(statusStr, 0x1f, szFmt);
        stS32 = 0;
    }
    else
    {
        DBG_ERR(68, "[%s:%d] invalid device status[%d].\n", MI_SYS_Proc_FuncName(), 68, enDevStatus);
        stS32 = -0x5ffbdffd;
    }
    return stS32;
}

void MI_DEBUG_Ai_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1564, "fail to alloc mem.\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = _MI_AI_DEBUG_OnDumpDevAttr;
        pRegFunc->OnDumpChannelAttr = _MI_AI_DEBUG_OnDumpChannelAttr;
        pRegFunc->OnExecCmd = _MI_AI_Debug_OnExecCmd;
        pRegFunc->OnDbgHalInit = HAL_AI_Debug_Init;
        pRegFunc->OnDbgHalDeInit = HAL_AI_Debug_Deinit;
        stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_AI, pRegFunc, (void ***)&g_pstAiModRefDbgParam);
        if (stS32 == 0)
        {
            CamOsMemRelease(pRegFunc);
            CamOsPrintf("mi ai debug init success\n");
            return;
        }
        CamOsMemRelease(pRegFunc);
        DBG_ERR(1589, "ai debug ops register fail\n");
    }
    return;
}

void MI_DEBUG_Ai_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AI);
    CamOsPrintf("mi ai debug deinit success\n");
    return;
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
    DBG_INFO(643, "MhalSetIfGain enAiIf[%d] s16LeftIfGain[%d] s16RightIfGain[%d].\n", u8If, s16Left, s16Right);
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetIfGain(u8If, s16Left, s16Right) != MI_SUCCESS)
    {
        DBG_ERR(653, "If[%d] MhalSetIfGain failed.\n", u8If);
        handle.OnPrintOut(handle, "MI AI device %d failed to set inf gain.\n", u8DevId);
        return MI_SUCCESS;
    }
    (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u8If].stGain.s16LeftGain = s16Left;
    (*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u8If].stGain.s16RightGain = s16Right;
    return MI_SUCCESS;
}

static void _MI_AI_DEBUG_PrintI2sRx(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Set)
{
    MI_AUDIO_I2sConfig_t *pstCfg = &(*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[u32Set].stExteCfg;
    char szMode[16] = {0};
    char szMclk[16] = {0};
    char szFormat[16] = {0};
    char szBitWidth[16] = {0};

    _MI_AI_IMPL_I2sModeToStr(pstCfg->enMode, szMode, sizeof(szMode));
    _MI_AI_IMPL_I2sFormatToStr(pstCfg->enFormat, szFormat, sizeof(szFormat));
    _MI_AI_IMPL_I2sMclkToStr(pstCfg->enMclk, szMclk, sizeof(szMclk));
    _MI_AI_IMPL_I2sBitWidthToStr(pstCfg->enBitWidth, szBitWidth, sizeof(szBitWidth));
    DBG_BANNER(handle, '-', "I2S RX %c", 'A' + u32Set);
    handle.OnPrintOut(handle, "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
    handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n", szMode, szMclk, szFormat, pstCfg->bSyncClock, pstCfg->u32TdmSlots, szBitWidth, pstCfg->enSampleRate);
    DBG_BANNER(handle, '-', "-");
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
    char szIf[16];
    MI_AI_If_e enIf;
    MI_U8 i;

    _MI_AI_IMPL_DevStatusToStr(pstDev->eDevStatus, szStatus, sizeof(szStatus));
    _MI_AI_IMPL_AudioFormatToStr(pstDev->stDevAttr.enFormat, szFormat, sizeof(szFormat));
    _MI_AI_IMPL_AudioSoundModeToStr(pstDev->stDevAttr.enSoundMode, szMode, sizeof(szMode));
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
        if (enIf >= E_MI_AI_IF_I2S_A_01 && enIf <= E_MI_AI_IF_I2S_D_ef)
        {
            abI2sRx[(enIf - E_MI_AI_IF_I2S_A_01) / 8] = TRUE;
        }
    }
    handle.OnPrintOut(handle, "\n");
    for (i = 0; i < 4; i++)
    {
        if (abI2sRx[i])
        {
            _MI_AI_DEBUG_PrintI2sRx(handle, i);
        }
    }
    DBG_BANNER(handle, '=', "End AI Dev%d Attr", u8DevId);
    return MI_SUCCESS;
}
