#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../aio/hal_common/mhal_audio_common.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "../ao/mi_ao_impl_datatype.h"
#include "mi_debug.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"

#define AO_GAIN_MIN     (-60)
#define AO_GAIN_MAX     30
#define AO_IF_NAME_LEN  128
#define AO_COMPENSATION 40

_MI_AO_ModRefOpsParam_t **g_pstAoModRefDbgParam;

static const MI_AO_If_e g_aenAoIf[] = {
    E_MI_AO_IF_DAC_AB, E_MI_AO_IF_DAC_CD, E_MI_AO_IF_I2S_A, E_MI_AO_IF_I2S_B, E_MI_AO_IF_ECHO_A, E_MI_AO_IF_HDMI_A,
};

static const char *const g_apcAoIfName[] = {"DAC_AB", "DAC_CD", "I2S_A", "I2S_B", "ECHO_A", "HDMI_A"};

static const char *const g_apcAoStatus[] = {
    [E_MI_AO_STATUS_UNINIT] = "uninit",
    [E_MI_AO_STATUS_OPENED] = "opened",
};

static const char *const g_apcAoSoundMode[] = {
    [E_MI_AUDIO_SOUND_MODE_MONO]   = "Mono",
    [E_MI_AUDIO_SOUND_MODE_STEREO] = "Stereo",
};

static const char *const g_apcAoChnMode[] = {
    [E_MI_AO_CHANNEL_MODE_STEREO]       = "Stereo",
    [E_MI_AO_CHANNEL_MODE_DOUBLE_MONO]  = "DoubleMono",
    [E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT]  = "DoubleLeft",
    [E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT] = "DoubleRight",
    [E_MI_AO_CHANNEL_MODE_EXCHANGE]     = "Exchange",
    [E_MI_AO_CHANNEL_MODE_ONLY_LEFT]    = "OnlyLeft",
    [E_MI_AO_CHANNEL_MODE_ONLY_RIGHT]   = "OnlyRight",
};

static const MI_DEBUG_I2sTiming_t g_astAoI2sTiming[] = {
    {"--pgm", offsetof(_MI_AUDIO_I2sInteConfig_t, bWsFmt), 1},
    {"--width", offsetof(_MI_AUDIO_I2sInteConfig_t, u8WsWidth), U8_MAX},
    {"--inv_bck", offsetof(_MI_AUDIO_I2sInteConfig_t, bBckInv), 1},
    {"--inv_wck", offsetof(_MI_AUDIO_I2sInteConfig_t, bWsInv), 1},
    {"--short_ff_mode", offsetof(_MI_AUDIO_I2sInteConfig_t, u8ShortFF), 3},
};

static MI_S32 _MI_AO_DEBUG_Illegal(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, const char *szCmd)
{
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in %s.\n", u8DevId, szCmd);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S64 _MI_AO_DEBUG_GetXrunUs(const _MI_AO_DevImplStatus_t *pstDev)
{
    MI_S32 s32Samples = pstDev->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO ? AO_COMPENSATION : AO_COMPENSATION / 2;

    if (!pstDev->u64LastStart2XrunUs || !pstDev->stDevAttr.enSampleRate)
    {
        return pstDev->u64LastStart2XrunUs;
    }
    return pstDev->u64LastStart2XrunUs + s32Samples * 1000000 / (MI_S32)pstDev->stDevAttr.enSampleRate;
}

static void _MI_AO_DEBUG_DumpIfs(MI_SYS_DEBUG_HANDLE_t handle, _MI_AO_DevImplStatus_t *pstDev)
{
    _MI_AO_ModRefOps_t *pstOps = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    char szName[AO_IF_NAME_LEN];
    _MI_AO_IfInfo_t *pstIf;
    MI_U32 i;

    handle.OnPrintOut(handle, "MI If : ");
    for (i = 0; i < ARRAY_SIZE(g_aenAoIf); i++)
    {
        if (pstDev->enAoIf & g_aenAoIf[i])
        {
            handle.OnPrintOut(handle, "%s ", g_apcAoIfName[i]);
        }
    }
    CamOsMemset(szName, 0, sizeof(szName));
    pstOps->MhalGetLeftIfToStr(pstDev, szName, sizeof(szName));
    handle.OnPrintOut(handle, "\n%-14s:%s\n", "Mhal Left If", szName);
    CamOsMemset(szName, 0, sizeof(szName));
    pstOps->MhalGetRightIfToStr(pstDev, szName, sizeof(szName));
    handle.OnPrintOut(handle, "%-14s:%s\n", "Mhal Right If", szName);
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "If Info:\n");
    for (i = 0; i < ARRAY_SIZE(g_aenAoIf); i++)
    {
        pstIf = &(*(*g_pstAoModRefDbgParam)->pIfImplInfo)[i];
        handle.OnPrintOut(handle, "%-7s: Volume(%-4d,%-4d) Mute(%d,%d) bIsMixing:%d\n", g_apcAoIfName[i], pstIf->stGain.s16LeftIfGain,
                          pstIf->stGain.s16RightIfGain, pstIf->stMute.bLeftMute, pstIf->stMute.bRightMute,
                          (g_aenAoIf[i] & pstDev->enAoIfIsMixing) != 0);
    }
    handle.OnPrintOut(handle, "\n");
    if (pstDev->enAoIf & E_MI_AO_IF_I2S_A)
    {
        MI_DEBUG_PrintI2s(handle, "I2S TX A", &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[0].stExteCfg);
    }
    if (pstDev->enAoIf & E_MI_AO_IF_I2S_B)
    {
        MI_DEBUG_PrintI2s(handle, "I2S TX B", &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[1].stExteCfg);
    }
}

static MI_S32 _MI_AO_DEBUG_DumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_AO_ModRefOps_t *pstOps     = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    MI_AO_Attr_t *pstAttr          = &pstDev->stDevAttr;
    MI_U16 u16DmaStatus            = 0;
    MI_U16 u16DmaState             = 0;
    MI_U32 u32BusySize             = 0;

    if (!pstDev)
    {
        return MI_AO_ERR_NULL_PTR;
    }
    pstOps->MhalGetCurrDataLen(u8DevId, &u32BusySize);
    pstOps->MhalGetDmaStatus(u8DevId, &u16DmaStatus, &u16DmaState);
    DBG_BANNER(handle, '=', "MI AO Dev%d Info", u8DevId);
    DBG_BANNER(handle, '-', "Start AO Dev%d Attr", u8DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  PeriodSize  ChannelMode  MixerSampleRate\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-10d  %-11s  %-15d\n\n", MI_DEBUG_NAME(g_apcAoStatus, pstDev->eDevStatus),
                      MI_DEBUG_AudioFormatName(pstAttr->enFormat), MI_DEBUG_NAME(g_apcAoSoundMode, pstAttr->enSoundMode),
                      pstAttr->enSampleRate, pstAttr->u32PeriodSize, MI_DEBUG_NAME(g_apcAoChnMode, pstAttr->enChannelMode),
                      pstAttr->enMixerSampleRate);
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize  DmaStatus  DmaState  bStart  bPause  FrmCnt\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d  %-10d  %-9d  %-6d  %-6d  %-lld\n\n", pstDev->stDmaBufInfo.u32BufSize, u32BusySize,
                      pstDev->stDmaBufInfo.u32BufSize - u32BusySize, pstDev->stTmpBufInfo.u32BufSize, u16DmaStatus, u16DmaState,
                      pstDev->bStartDma, pstDev->bPauseDma, pstDev->u64WriteTotalFrmCnt);
    handle.OnPrintOut(handle, "bXrun  XrunIsrCnt  LastStart2XrunUs  LastStart2XrunBytes  LastAppWriteSize\n");
    handle.OnPrintOut(handle, "%-5d  %-10d  %-16lld  %-19lld  %-16d\n\n", pstDev->bXrun, CamOsAtomicRead(&pstDev->u32XrunIsrCnt),
                      _MI_AO_DEBUG_GetXrunUs(pstDev), pstDev->u64LastStart2XrunBytes, pstDev->u32LastAppWriteSize);
    handle.OnPrintOut(handle, "DpgaGain    DpgaMute\n");
    handle.OnPrintOut(handle, "(%-4d,%-4d) (%d,%d)\n\n", pstDev->astDpgaInfo[0].s16DpgaGain, pstDev->astDpgaInfo[1].s16DpgaGain,
                      pstDev->astDpgaInfo[0].bDpgaMute, pstDev->astDpgaInfo[1].bDpgaMute);
    _MI_AO_DEBUG_DumpIfs(handle, pstDev);
    DBG_BANNER(handle, '-', "End AO Dev%d Attr", u8DevId);
    DBG_BANNER(handle, '=', "=");
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_SetDpgaVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    MI_S32 as32Gain[ARRAY_SIZE(pstDev->astDpgaInfo)];
    MI_U32 u32Fading;
    MI_U32 i;

    if (!MI_DEBUG_ParseInt((char *)argv[1], AO_GAIN_MIN, AO_GAIN_MAX, &as32Gain[0])
        || !MI_DEBUG_ParseInt((char *)argv[2], AO_GAIN_MIN, AO_GAIN_MAX, &as32Gain[1])
        || !MI_DEBUG_ParseNum((char *)argv[3], E_MI_AO_GAIN_FADING_64_SAMPLE, &u32Fading))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_dpga_volume");
    }
    for (i = 0; i < ARRAY_SIZE(as32Gain); i++)
    {
        if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaGain(u8DevId, i, as32Gain[i], u32Fading) != MI_SUCCESS)
        {
            return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_dpga_volume");
        }
        pstDev->astDpgaInfo[i].s16DpgaGain = as32Gain[i];
        pstDev->astDpgaInfo[i].enFading    = u32Fading;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_SetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]  = {1, 1, E_MI_AO_GAIN_FADING_64_SAMPLE};
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 i;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_dpga_mute");
    }
    for (i = 0; i < ARRAY_SIZE(pstDev->astDpgaInfo); i++)
    {
        if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalDpgaMute(u8DevId, i, au32Val[i], au32Val[2]) != MI_SUCCESS)
        {
            return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_dpga_mute");
        }
        pstDev->astDpgaInfo[i].bDpgaMute = au32Val[i];
        pstDev->astDpgaInfo[i].enFading  = au32Val[2];
    }
    return MI_SUCCESS;
}

static _MI_AO_IfInfo_t *_MI_AO_DEBUG_GetIf(MI_U32 u32If)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_aenAoIf); i++)
    {
        if (g_aenAoIf[i] == u32If)
        {
            return &(*(*g_pstAoModRefDbgParam)->pIfImplInfo)[i];
        }
    }
    return NULL;
}

static MI_S32 _MI_AO_DEBUG_SetIfVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_IfInfo_t *pstIf = NULL;
    MI_S32 s32Right;
    MI_S32 s32Left;
    MI_U32 u32If;

    if (MI_DEBUG_ParseNum((char *)argv[1], E_MI_AO_IF_HDMI_A, &u32If))
    {
        pstIf = _MI_AO_DEBUG_GetIf(u32If);
    }
    if (!pstIf || !MI_DEBUG_ParseInt((char *)argv[2], S16_MIN, S16_MAX, &s32Left)
        || !MI_DEBUG_ParseInt((char *)argv[3], S16_MIN, S16_MAX, &s32Right)
        || (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetIfGain(u32If, s32Left, s32Right) != MI_SUCCESS)
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_inf_volume");
    }
    pstIf->stGain.s16LeftIfGain  = s32Left;
    pstIf->stGain.s16RightIfGain = s32Right;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_SetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {E_MI_AO_IF_HDMI_A, 1, 1};
    _MI_AO_IfInfo_t *pstIf        = NULL;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        pstIf = _MI_AO_DEBUG_GetIf(au32Val[0]);
    }
    if (!pstIf || (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetIfMute(au32Val[0], au32Val[1], au32Val[2]) != MI_SUCCESS)
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_inf_mute");
    }
    pstIf->stMute.bLeftMute  = au32Val[1];
    pstIf->stMute.bRightMute = au32Val[2];
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_SinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {0, 1};
    _MI_AO_ModRefOps_t *pstOps    = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "singen");
    }
    s32Ret = au32Val[1] ? pstOps->MhalSineGenStart(au32Val[0], (*g_pstAoModRefDbgParam)->pDevImplStatus[au32Val[0]].stDevAttr.enSampleRate)
                        : pstOps->MhalSineGenStop(au32Val[0]);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AO_DEBUG_Illegal(handle, u8DevId, "singen");
}

static MI_BOOL _MI_AO_DEBUG_ChnModeFits(MI_AUDIO_SoundMode_e enSoundMode, MI_AO_ChannelMode_e enChnMode)
{
    if (enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO)
    {
        return enChnMode != E_MI_AO_CHANNEL_MODE_STEREO && enChnMode != E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT
               && enChnMode != E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT && enChnMode != E_MI_AO_CHANNEL_MODE_EXCHANGE;
    }
    return enSoundMode != E_MI_AUDIO_SOUND_MODE_STEREO
           || (enChnMode != E_MI_AO_CHANNEL_MODE_DOUBLE_MONO && enChnMode != E_MI_AO_CHANNEL_MODE_ONLY_LEFT
               && enChnMode != E_MI_AO_CHANNEL_MODE_ONLY_RIGHT);
}

static MI_S32 _MI_AO_DEBUG_SetChnMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    MI_U32 u32Mode;

    if (!MI_DEBUG_ParseNum((char *)argv[1], E_MI_AO_CHANNEL_MODE_ONLY_RIGHT, &u32Mode))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_chn_mode");
    }
    if (!_MI_AO_DEBUG_ChnModeFits(pstDev->stDevAttr.enSoundMode, u32Mode))
    {
        handle.OnPrintOut(handle, "Channel mode[%d] and sound mode[%d] does not match.\n", u32Mode, pstDev->stDevAttr.enSoundMode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetChannelMode(u8DevId, u32Mode) != MI_SUCCESS)
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_chn_mode");
    }
    pstDev->stDevAttr.enChannelMode = u32Mode;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_DumpData(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_ModRefOps_t *pstOps     = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;
    MI_BOOL bOn;

    if (!MI_DEBUG_ParseOnOff((char *)argv[2], &bOn) || pstDev->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "dump_data");
    }
    if (bOn == pstDev->bDumpEnable)
    {
        return MI_SUCCESS;
    }
    if (!bOn)
    {
        pstDev->bDumpEnable = FALSE;
        return pstOps->CloseDumpPcmFile(pstDev);
    }
    if (pstOps->OpenDumpPcmFile(pstDev, (char *)argv[1]) != MI_SUCCESS)
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "dump_data");
    }
    pstDev->bDumpEnable = TRUE;
    return MI_SUCCESS;
}

static MI_BOOL _MI_AO_DEBUG_ParseI2s(const char *szText, MI_AO_If_e *penIf)
{
    *penIf = strcmp(szText, "I2S_A") ? E_MI_AO_IF_I2S_B : E_MI_AO_IF_I2S_A;
    return !strcmp(szText, "I2S_A") || !strcmp(szText, "I2S_B");
}

static MI_S32 _MI_AO_DEBUG_SetI2sSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, 1, 1, 1};
    MI_U32 au32Swap[ARRAY_SIZE(au32Max)];
    MI_AO_If_e enIf;

    if (!_MI_AO_DEBUG_ParseI2s((char *)argv[1], &enIf) || !MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Swap))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_i2s_dynamic_swap");
    }
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetI2sTxChSwap(enIf, au32Swap[0], au32Swap[1], au32Swap[2], au32Swap[3]) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AO failed to call MHAL.\n");
        return MI_AO_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_SetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AUDIO_I2sInteConfig_t *pstCfg;
    MI_AO_If_e enIf;
    MI_BOOL bOn;
    MI_S32 s32Set;

    if (!_MI_AO_DEBUG_ParseI2s((char *)argv[1], &enIf) || !MI_DEBUG_ParseOnOff((char *)argv[4], &bOn))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_i2s_timing");
    }
    if (_MI_AO_DEBUG_GetIf(enIf)->eIfStatus != E_MI_AO_IF_STATUS_UNINIT)
    {
        handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AO_Open, MI_AO_SetI2SConfig)----After open AO device, before set I2S config.\n");
        return MI_AO_ERR_BUSY;
    }
    s32Set = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->I2sIfToI2sSet(enIf);
    if (s32Set < 0 || s32Set >= ARRAY_SIZE(*(*g_pstAoModRefDbgParam)->pI2sTxConfig))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_i2s_timing");
    }
    pstCfg = &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[s32Set].stInteCfg;
    if (!MI_DEBUG_SetI2sTiming(g_astAoI2sTiming, ARRAY_SIZE(g_astAoI2sTiming), &argv[2], pstCfg))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "set_i2s_timing");
    }
    pstCfg->bDetailNeed = bOn;
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astAoCmd[] = {
    {"set_dpga_volume", "[LeftVolume] [RightVolume] [Fading 0..7], volume -60..30", 3, _MI_AO_DEBUG_SetDpgaVolume},
    {"set_inf_volume", "[If] [LeftVolume] [RightVolume], If: DAC_AB(1), DAC_CD(2), I2S_A(4), I2S_B(8), ECHO_A(16), HDMI_A(32)", 3,
     _MI_AO_DEBUG_SetIfVolume},
    {"set_dpga_mute", "[LeftMute] [RightMute] [Fading 0..7]", 3, _MI_AO_DEBUG_SetDpgaMute},
    {"set_inf_mute", "[If] [LeftMute] [RightMute], If as in set_inf_volume", 3, _MI_AO_DEBUG_SetIfMute},
    {"singen", "[SinGen Index 0] [Enable]", 2, _MI_AO_DEBUG_SinGen},
    {"set_chn_mode", "[Stereo(0), DoubleMono(1), DoubleLeft(2), DoubleRight(3), Exchange(4), OnlyLeft(5), OnlyRight(6)]", 1,
     _MI_AO_DEBUG_SetChnMode},
    {"dump_data", "[Path] [ON/on/1, OFF/off/0]", 2, _MI_AO_DEBUG_DumpData},
    {"set_i2s_dynamic_swap", "[I2S_A/I2S_B] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8], after MI_AO_Open", 5, _MI_AO_DEBUG_SetI2sSwap},
    {"set_i2s_timing",
     "[I2S_A/I2S_B] [--pgm 0/1, --width 0..255, --inv_bck 0/1, --inv_wck 0/1, --short_ff_mode 1/2/3] [enable], before MI_AO_SetI2SConfig", 4,
     _MI_AO_DEBUG_SetI2sTiming},
};

static MI_S32 _MI_AO_DEBUG_ExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astAoCmd, ARRAY_SIZE(g_astAoCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stAoOps = {
    .OnDumpDevAttr = _MI_AO_DEBUG_DumpDevAttr,
    .OnExecCmd     = _MI_AO_DEBUG_ExecCmd,
};

void MI_DEBUG_Ao_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_AO, "ao", &g_stAoOps, (void ***)&g_pstAoModRefDbgParam);
}

void MI_DEBUG_Ao_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AO);
}
