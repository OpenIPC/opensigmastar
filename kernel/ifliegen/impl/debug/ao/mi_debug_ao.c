#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "mhal_audio_common.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_ao_impl_datatype.h"
#include "mi_debug.h"
#include "mi_debug_ao.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define AO_IF_NAME_LEN  32
#define AO_IF_LIST_LEN  128
#define AO_COMPENSATION 40
#define AO_DEV_NUM      9

#define AO_SINGEN_DEV0     0
#define AO_SINGEN_I2S_TX_A 10

_MI_AO_ModRefOpsParam_t **g_pstAoModRefDbgParam;

typedef struct
{
    MI_AO_If_e enIf;
    const char *szName;
} MI_AO_DEBUG_If_t;

static const MI_AO_If_e g_aenAoIf[] = {
    E_MI_AO_IF_DAC_AB, E_MI_AO_IF_DAC_CD, E_MI_AO_IF_I2S_A, E_MI_AO_IF_I2S_B, E_MI_AO_IF_ECHO_A, E_MI_AO_IF_HDMI_A, E_MI_AO_IF_I2S_C,
};

static const MI_AO_DEBUG_If_t g_astAoIfName[] = {
    {E_MI_AO_IF_DAC_AB, "DAC_AB"},       {E_MI_AO_IF_DAC_CD, "DAC_CD"},       {E_MI_AO_IF_I2S_A, "I2S_A"},
    {E_MI_AO_IF_I2S_B, "I2S_B"},         {E_MI_AO_IF_ECHO_A, "ECHO_A"},       {E_MI_AO_IF_HDMI_A, "HDMI_A"},
    {E_MI_AO_IF_I2S_C, "I2S_C"},         {E_MI_AO_IF_I2S_A_SRC, "I2S_A_SRC"}, {E_MI_AO_IF_I2S_B_SRC, "I2S_B_SRC"},
    {E_MI_AO_IF_I2S_C_SRC, "I2S_C_SRC"},
};

static const MI_AO_If_e g_aenAoI2s[] = {E_MI_AO_IF_I2S_A, E_MI_AO_IF_I2S_B, E_MI_AO_IF_I2S_C};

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

static MI_S32 _MI_AO_DEBUG_Illegal(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, const char *szCmd)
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

static void _MI_AO_DEBUG_DumpAttr(mi_sys_DebugHandle_t handle, _MI_AO_DevImplStatus_t *pstDev)
{
    MI_AO_Attr_t *pstAttr = &pstDev->stDevAttr;

    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| static running parameters                                |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "%-18s %17s\n", "DevStatus", MI_DEBUG_NAME(g_apcAoStatus, pstDev->eDevStatus));
    handle.OnPrintOut(handle, "%-18s %17s\n", "Format", MI_DEBUG_AudioFormatName(pstAttr->enFormat));
    handle.OnPrintOut(handle, "%-18s %17s\n", "SoundMode", MI_DEBUG_NAME(g_apcAoSoundMode, pstAttr->enSoundMode));
    handle.OnPrintOut(handle, "%-18s %17d\n", "SampleRate", pstAttr->enSampleRate);
    handle.OnPrintOut(handle, "%-18s %17d\n", "PeriodSize", pstAttr->u32PeriodSize);
    handle.OnPrintOut(handle, "%-18s %17s\n", "ChannelMode", MI_DEBUG_NAME(g_apcAoChnMode, pstAttr->enChannelMode));
    handle.OnPrintOut(handle, "%-18s %17d\n", "MixerSampleRate", pstAttr->enMixerSampleRate);
}

static void _MI_AO_DEBUG_DumpRunState(mi_sys_DebugHandle_t handle, _MI_AO_DevImplStatus_t *pstDev)
{
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| run time State                                           |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "%-18s %17d\n", "bXrun", pstDev->bXrun);
    handle.OnPrintOut(handle, "%-18s %17d\n", "XrunIsrCnt", CamOsAtomicRead(&pstDev->u32XrunIsrCnt));
    handle.OnPrintOut(handle, "%-18s %17lld\n", "LastStart2XrunUs", _MI_AO_DEBUG_GetXrunUs(pstDev));
    handle.OnPrintOut(handle, "%-18s %17llu\n", "LastStart2XrunBytes", pstDev->u64LastStart2XrunBytes);
    handle.OnPrintOut(handle, "%-18s %17d\n", "LastAppWriteSize", pstDev->u32LastAppWriteSize);
}

static void _MI_AO_DEBUG_DumpIfNames(mi_sys_DebugHandle_t handle, _MI_AO_DevImplStatus_t *pstDev)
{
    _MI_AO_ModRefOps_t *pstOps = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    char szName[AO_IF_LIST_LEN];
    MI_U32 u32Len = 0;
    MI_U32 i;

    szName[0] = 0;
    for (i = 0; i < ARRAY_SIZE(g_astAoIfName); i++)
    {
        if (pstDev->enAoIf & g_astAoIfName[i].enIf)
        {
            u32Len += CamOsSnprintf(&szName[u32Len], sizeof(szName) - u32Len, "%s ", g_astAoIfName[i].szName);
        }
    }
    handle.OnPrintOut(handle, "%-18s %17s\n", "MI If", szName);
    CamOsMemset(szName, 0, sizeof(szName));
    pstOps->MhalGetLeftIfToStr(pstDev, szName, AO_IF_NAME_LEN);
    handle.OnPrintOut(handle, "%-18s %17s\n", "Mhal Left If", szName);
    CamOsMemset(szName, 0, sizeof(szName));
    pstOps->MhalGetRightIfToStr(pstDev, szName, AO_IF_NAME_LEN);
    handle.OnPrintOut(handle, "%-18s %17s\n", "Mhal Right If", szName);
}

static void _MI_AO_DEBUG_DumpDmaState(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, _MI_AO_DevImplStatus_t *pstDev)
{
    _MI_AO_DpgaInfo_t *pstDpga = pstDev->astDpgaInfo;
    MI_U32 u32FreeSize         = 0;
    MI_U32 u32BusySize         = 0;

    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalGetCurrDataLen(u8DevId, &u32BusySize) == MI_SUCCESS)
    {
        u32FreeSize = pstDev->stDmaBufInfo.u32BufSize - u32BusySize;
    }
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| dma setting State                                        |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "%-18s %17d\n", "DmaBufSize", pstDev->stDmaBufInfo.u32BufSize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "DmaBusySize", u32BusySize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "DmaFreeSize", u32FreeSize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "TmpBufSize", pstDev->stTmpBufInfo.u32BufSize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "bStart", pstDev->bStartDma);
    handle.OnPrintOut(handle, "%-18s %17d\n", "bPause", pstDev->bPauseDma);
    handle.OnPrintOut(handle, "%-18s %17lld\n", "FrmCnt", pstDev->u64WriteTotalFrmCnt);
    handle.OnPrintOut(handle, "%-18s (%d,%15d)\n", "DpgaGain", pstDpga[0].s16DpgaGain, pstDpga[1].s16DpgaGain);
    handle.OnPrintOut(handle, "%-18s (%d,%15d)\n", "DpgaMute", pstDpga[0].bDpgaMute, pstDpga[1].bDpgaMute);
    _MI_AO_DEBUG_DumpIfNames(handle, pstDev);
}

static void _MI_AO_DEBUG_DumpIfs(mi_sys_DebugHandle_t handle, _MI_AO_DevImplStatus_t *pstDev)
{
    char szName[AO_IF_NAME_LEN];
    _MI_AO_IfInfo_t *pstIf;
    MI_U32 i;

    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| IF Info                                                  |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    for (i = 0; i < ARRAY_SIZE(g_aenAoIf); i++)
    {
        pstIf = &(*(*g_pstAoModRefDbgParam)->pIfImplInfo)[i];
        CamOsMemset(szName, 0, sizeof(szName));
        (*g_pstAoModRefDbgParam)->pstAoProcfsOps->IfToStr(g_aenAoIf[i], szName, sizeof(szName));
        handle.OnPrintOut(handle, "\033[1;32m%-18s\n\033[0m", szName);
        handle.OnPrintOut(handle, "%-18s (%d,%15d)\n", "Volume", pstIf->stGain.s16LeftIfGain, pstIf->stGain.s16RightIfGain);
        handle.OnPrintOut(handle, "%-18s (%d,%15d)\n", "Mute", pstIf->stMute.bLeftMute, pstIf->stMute.bRightMute);
        handle.OnPrintOut(handle, "%-18s %17d\n", "bIsMixing", (g_aenAoIf[i] & pstDev->enAoIfIsMixing) != 0);
    }
}

static void _MI_AO_DEBUG_DumpI2s(mi_sys_DebugHandle_t handle, _MI_AO_DevImplStatus_t *pstDev)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_aenAoI2s); i++)
    {
        if (pstDev->enAoIf & g_aenAoI2s[i])
        {
            handle.OnPrintOut(handle, AUDIO_LINE);
            handle.OnPrintOut(handle, "| I2S TX %c                                               |\n", AUDIO_I2S_FIRST + i);
            handle.OnPrintOut(handle, AUDIO_LINE);
            MI_DEBUG_PrintI2s(handle, &(*(*g_pstAoModRefDbgParam)->pI2sTxConfig)[i].stExteCfg);
            DBG_BANNER(handle, '-', "-");
        }
    }
}

static MI_S32 _MI_AO_DEBUG_DumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev = pUsrData;

    if (!pstDev)
    {
        return MI_AO_ERR_NULL_PTR;
    }
    DBG_BANNER(handle, '=', "MI AO Dev%d Info", u8DevId);
    DBG_BANNER(handle, '-', "\033[1;31mStart AO Dev%d Attr\033[0m", u8DevId);
    _MI_AO_DEBUG_DumpAttr(handle, pstDev);
    _MI_AO_DEBUG_DumpRunState(handle, pstDev);
    _MI_AO_DEBUG_DumpDmaState(handle, u8DevId, pstDev);
    _MI_AO_DEBUG_DumpIfs(handle, pstDev);
    _MI_AO_DEBUG_DumpI2s(handle, pstDev);
    DBG_BANNER_WIDTH(handle, 94, '-', "\033[1;31mEnd AO Dev%d Attr\033[0m", u8DevId);
    DBG_BANNER(handle, '=', "=");
    return MI_SUCCESS;
}

static _MI_AO_DevImplStatus_t *_MI_AO_DEBUG_GetDev(MI_U8 u8DevId)
{
    return &(*g_pstAoModRefDbgParam)->pDevImplStatus[u8DevId];
}

static MI_S32 _MI_AO_DEBUG_SetDpgaVolume(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev = _MI_AO_DEBUG_GetDev(u8DevId);
    MI_S32 as32Gain[ARRAY_SIZE(pstDev->astDpgaInfo)];
    MI_U32 u32Fading;
    MI_U32 i;

    if (!MI_DEBUG_ParseInt((char *)argv[1], AUDIO_GAIN_MIN, AUDIO_GAIN_MAX, &as32Gain[0])
        || !MI_DEBUG_ParseInt((char *)argv[2], AUDIO_GAIN_MIN, AUDIO_GAIN_MAX, &as32Gain[1])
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

static MI_S32 _MI_AO_DEBUG_SetDpgaMute(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]  = {1, 1, E_MI_AO_GAIN_FADING_64_SAMPLE};
    _MI_AO_DevImplStatus_t *pstDev = _MI_AO_DEBUG_GetDev(u8DevId);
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

static MI_S32 _MI_AO_DEBUG_SetIfVolume(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_IfInfo_t *pstIf = NULL;
    MI_S32 s32Right;
    MI_S32 s32Left;
    MI_U32 u32If;

    if (MI_DEBUG_ParseNum((char *)argv[1], E_MI_AO_IF_I2S_C, &u32If))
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

static MI_S32 _MI_AO_DEBUG_SetIfMute(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {E_MI_AO_IF_I2S_C, 1, 1};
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

static MI_AUDIO_SampleRate_e _MI_AO_DEBUG_FindSampleRate(MI_AO_If_e enIf)
{
    MI_U32 i;

    for (i = 0; i < AO_DEV_NUM; i++)
    {
        if (_MI_AO_DEBUG_GetDev(i)->enAoIf == enIf)
        {
            return _MI_AO_DEBUG_GetDev(i)->stDevAttr.enSampleRate;
        }
    }
    return E_MI_AUDIO_SAMPLE_RATE_8000;
}

static MI_S32 _MI_AO_DEBUG_SinGen(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {AO_SINGEN_I2S_TX_A, 1};
    _MI_AO_ModRefOps_t *pstOps    = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_AUDIO_SampleRate_e enRate;
    MI_S32 s32Gain = 0;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val)
        || (au32Val[0] != AO_SINGEN_DEV0 && au32Val[0] != AO_SINGEN_I2S_TX_A)
        || (argc > 3 && !MI_DEBUG_ParseInt((char *)argv[3], S8_MIN, S8_MAX, &s32Gain)))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "singen");
    }
    enRate = au32Val[0] == AO_SINGEN_DEV0 ? _MI_AO_DEBUG_GetDev(0)->stDevAttr.enSampleRate : _MI_AO_DEBUG_FindSampleRate(E_MI_AO_IF_I2S_A);
    s32Ret = au32Val[1] ? pstOps->MhalSineGenStart(au32Val[0], enRate, s32Gain) : pstOps->MhalSineGenStop(au32Val[0]);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AO_DEBUG_Illegal(handle, u8DevId, "singen");
}

static MI_S32 _MI_AO_DEBUG_SetChnMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "set_chn_mode does nothing on this chip.\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_DEBUG_SwitchDump(_MI_AO_DevImplStatus_t *pstDev, char *szPath, MI_BOOL bOn)
{
    _MI_AO_ModRefOps_t *pstOps = (*g_pstAoModRefDbgParam)->pstAoProcfsOps;
    MI_S32 s32Ret              = MI_SUCCESS;

    if (pstDev->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        return MI_AO_ERR_NOT_PERM;
    }
    if (bOn != pstDev->bDumpEnable)
    {
        s32Ret = bOn ? pstOps->OpenDumpPcmFile(pstDev, szPath) : pstOps->CloseDumpPcmFile(pstDev);
        if (s32Ret == MI_SUCCESS)
        {
            pstDev->bDumpEnable = bOn;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AO_DEBUG_DumpData(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pstDev = _MI_AO_DEBUG_GetDev(u8DevId);
    MI_BOOL bOn;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseOnOff((char *)argv[2], &bOn))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "dump_data");
    }
    CamOsRwsemDownRead(&pstDev->stDevStatusLock);
    CamOsRwsemDownWrite(&pstDev->stDevWriteLock);
    s32Ret = _MI_AO_DEBUG_SwitchDump(pstDev, (char *)argv[1], bOn);
    CamOsRwsemUpWrite(&pstDev->stDevWriteLock);
    CamOsRwsemUpRead(&pstDev->stDevStatusLock);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AO_DEBUG_Illegal(handle, u8DevId, "dump_data");
}

static MI_BOOL _MI_AO_DEBUG_ParseI2s(const char *szText, MI_AO_If_e *penIf)
{
    *penIf = strcmp(szText, "I2S_A") ? E_MI_AO_IF_I2S_B : E_MI_AO_IF_I2S_A;
    return !strcmp(szText, "I2S_A") || !strcmp(szText, "I2S_B");
}

static MI_S32 _MI_AO_DEBUG_SetI2sSwap(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AO_DEBUG_SetI2sTiming(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AO_DEBUG_AdjustSample(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Power;
    MI_S32 s32Rate;

    if (!MI_DEBUG_ParseInt((char *)argv[1], S32_MIN, S32_MAX, &s32Rate)
        || !MI_DEBUG_ParseNum((char *)argv[2], AUDIO_POWER_MAX, &u32Power))
    {
        return _MI_AO_DEBUG_Illegal(handle, u8DevId, "adjust_sample");
    }
    if ((*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalAoAdjustRate(u8DevId, s32Rate, u32Power) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AO failed to call MHAL.\n");
        return MI_AO_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astAoCmd[] = {
    {"set_dpga_volume", "[LeftVolume] [RightVolume] [Fading 0..7], volume -127..128", 3, _MI_AO_DEBUG_SetDpgaVolume},
    {"set_inf_volume", "[If] [LeftVolume] [RightVolume], If: DAC_AB(1), DAC_CD(2), I2S_A(4), I2S_B(8), ECHO_A(16), HDMI_A(32), I2S_C(64)", 3,
     _MI_AO_DEBUG_SetIfVolume},
    {"set_dpga_mute", "[LeftMute] [RightMute] [Fading 0..7]", 3, _MI_AO_DEBUG_SetDpgaMute},
    {"set_inf_mute", "[If] [LeftMute] [RightMute], If as in set_inf_volume", 3, _MI_AO_DEBUG_SetIfMute},
    {"singen", "[SinGen Index: Device0(0), I2S_TX_A(10)] [Enable] [Gain -128..127, default 0]", 2, _MI_AO_DEBUG_SinGen},
    {"set_chn_mode", "[Stereo(0), DoubleMono(1), DoubleLeft(2), DoubleRight(3), Exchange(4), OnlyLeft(5), OnlyRight(6)]", 1,
     _MI_AO_DEBUG_SetChnMode},
    {"dump_data", "[Path] [ON/on/1, OFF/off/0]", 2, _MI_AO_DEBUG_DumpData},
    {"set_i2s_dynamic_swap", "[I2S_A/I2S_B] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8], after MI_AO_Open", 5, _MI_AO_DEBUG_SetI2sSwap},
    {"set_i2s_timing",
     "[I2S_A/I2S_B] [--pgm 0/1, --width 0..255, --inv_bck 0/1, --inv_wck 0/1, --short_ff_mode 1/2/3] [enable], before MI_AO_SetI2SConfig", 4,
     _MI_AO_DEBUG_SetI2sTiming},
    {"adjust_sample", "[sample_rate_offset] [power threshold 0..31]", 2, _MI_AO_DEBUG_AdjustSample},
};

static MI_S32 _MI_AO_DEBUG_ExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astAoCmd, ARRAY_SIZE(g_astAoCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stAoOps = {
    .OnDumpDevAttr  = _MI_AO_DEBUG_DumpDevAttr,
    .OnExecCmd      = _MI_AO_DEBUG_ExecCmd,
    .OnDbgHalInit   = HAL_AO_Debug_Init,
    .OnDbgHalDeInit = HAL_AO_Debug_Deinit,
};

void MI_DEBUG_Ao_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_AO, "ao", &g_stAoOps, (void ***)&g_pstAoModRefDbgParam);
}

void MI_DEBUG_Ao_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AO);
    CamOsPrintf("mi ao debug deinit success.\n");
}
