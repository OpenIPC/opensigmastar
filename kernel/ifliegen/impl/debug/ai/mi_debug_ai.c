#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "mi_ai_datatype.h"
#include "mi_ai_impl_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_debug.h"
#include "mi_debug_ai.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define AI_ECHO_CHN_GRP 0xff
#define AI_I2S_NUM      4
#define AI_I2S_IF_NUM   8
#define AI_DEV_NUM      9

#define AI_SINGEN_DEV0     0
#define AI_SINGEN_ADC_AB   11
#define AI_SINGEN_I2S_RX_A 13

_MI_AI_ModRefOpsParam_t **g_pstAiModRefDbgParam;

static const char *const g_apcAiStatus[] = {
    [E_MI_AI_STATUS_UNINIT]   = "uninit",
    [E_MI_AI_STATUS_OPENED]   = "opened",
    [E_MI_AI_STATUS_ATTACHED] = "attached",
    [E_MI_AI_STATUS_STARTED]  = "started",
};

static const char *const g_apcAiSoundMode[] = {
    [E_MI_AUDIO_SOUND_MODE_MONO]   = "Mono",
    [E_MI_AUDIO_SOUND_MODE_STEREO] = "Stereo",
    [E_MI_AUDIO_SOUND_MODE_4CH]    = "4Ch",
    [E_MI_AUDIO_SOUND_MODE_6CH]    = "6Ch",
    [E_MI_AUDIO_SOUND_MODE_8CH]    = "8Ch",
};

static const MI_DEBUG_I2sTiming_t g_astAiI2sTiming[] = {
    {"--pgm", offsetof(_MI_AUDIO_I2sInteConfig_t, bWsFmt), 1},
    {"--width", offsetof(_MI_AUDIO_I2sInteConfig_t, u8WsWidth), U8_MAX},
    {"--inv_bck", offsetof(_MI_AUDIO_I2sInteConfig_t, bBckInv), 1},
    {"--inv_wck", offsetof(_MI_AUDIO_I2sInteConfig_t, bWsInv), 1},
    {"--short_ff_mode", offsetof(_MI_AUDIO_I2sInteConfig_t, u8ShortFF), 3},
};

static MI_BOOL _MI_AI_DEBUG_IsAttached(const _MI_AI_DevImplStatus_t *pstDev)
{
    return pstDev->eDevStatus == E_MI_AI_STATUS_ATTACHED || pstDev->eDevStatus == E_MI_AI_STATUS_STARTED;
}

static MI_S32 _MI_AI_DEBUG_Illegal(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, const char *szCmd)
{
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in %s.\n", u8DevId, szCmd);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static void _MI_AI_DEBUG_DumpIfs(mi_sys_DebugHandle_t handle, _MI_AI_DevImplStatus_t *pstDev)
{
    MI_U32 u32IfNum             = min_t(MI_U32, pstDev->u8MhalChnCnt / 2, ARRAY_SIZE(pstDev->aenAiIfs));
    MI_BOOL abI2sRx[AI_I2S_NUM] = {FALSE};
    _MI_AI_IMPL_IfInfo_t *pstIf;
    MI_AI_If_e enIf;
    char szIf[16];
    MI_U32 i;

    for (i = 0; i < u32IfNum; i++)
    {
        enIf = pstDev->aenAiIfs[i];
        if (enIf >= ARRAY_SIZE(*(*g_pstAiModRefDbgParam)->pIfImplInfo))
        {
            continue;
        }
        CamOsMemset(szIf, 0, sizeof(szIf));
        (*g_pstAiModRefDbgParam)->pstAiProcfsOps->IfToStr(enIf, szIf, sizeof(szIf));
        pstIf = &(*(*g_pstAiModRefDbgParam)->pIfImplInfo)[enIf];
        handle.OnPrintOut(handle, "%-18s %s %4d,%4d %+8s %4d,%4d\n", szIf, "Gain", pstIf->stGain.s16LeftGain, pstIf->stGain.s16RightGain,
                          "Mute", pstIf->stMute.bLeftMute, pstIf->stMute.bRightMute);
        if (enIf >= E_MI_AI_IF_I2S_A_01 && enIf <= E_MI_AI_IF_I2S_D_ef)
        {
            abI2sRx[(enIf - E_MI_AI_IF_I2S_A_01) / AI_I2S_IF_NUM] = TRUE;
        }
    }
    handle.OnPrintOut(handle, "\n");
    for (i = 0; i < AI_I2S_NUM; i++)
    {
        if (abI2sRx[i])
        {
            handle.OnPrintOut(handle, AUDIO_LINE);
            handle.OnPrintOut(handle, "| I2S RX %c                                               |\n", AUDIO_I2S_FIRST + i);
            handle.OnPrintOut(handle, AUDIO_LINE);
            MI_DEBUG_PrintI2s(handle, &(*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[i].stExteCfg);
        }
    }
}

static void _MI_AI_DEBUG_DumpAttr(mi_sys_DebugHandle_t handle, _MI_AI_DevImplStatus_t *pstDev)
{
    MI_AI_Attr_t *pstAttr = &pstDev->stDevAttr;
    MI_U64 u64PeriodUs    = 0;

    if (pstAttr->enSampleRate)
    {
        u64PeriodUs = (MI_U64)pstAttr->u32PeriodSize * 1000000 / pstAttr->enSampleRate;
    }
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| static running parameters                                |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "%-18s %17s\n", "DevStatus", MI_DEBUG_NAME(g_apcAiStatus, pstDev->eDevStatus));
    handle.OnPrintOut(handle, "%-18s %17s\n", "Format", MI_DEBUG_AudioFormatName(pstAttr->enFormat));
    handle.OnPrintOut(handle, "%-18s %17s\n", "SoundMode", MI_DEBUG_NAME(g_apcAiSoundMode, pstAttr->enSoundMode));
    handle.OnPrintOut(handle, "%-18s %17d\n", "SampleRate", pstAttr->enSampleRate);
    handle.OnPrintOut(handle, "%-18s %17d\n", "Interleaved", pstAttr->bInterleaved);
    handle.OnPrintOut(handle, "%-18s %17d\n", "PeriodSize", pstAttr->u32PeriodSize);
    handle.OnPrintOut(handle, "%-18s %17llu\n", "PeriodToUs", u64PeriodUs);
}

static void _MI_AI_DEBUG_DumpRunState(mi_sys_DebugHandle_t handle, _MI_AI_DevImplStatus_t *pstDev)
{
    MI_S64 s64TriggerUs = 0;

    if (pstDev->stLastMonotonicTime.nSec || pstDev->stLastMonotonicTime.nNanoSec)
    {
        s64TriggerUs = CamOsTimeDiff(&pstDev->stLastMonotonicTime, &pstDev->stCurMonotonicTime, CAM_OS_TIME_DIFF_US);
    }
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| run time State                                           |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "%-18s %17s\n", "Interrupt", pstDev->bUsedDmaInterrupt ? "wdma-irq" : "hw-timer");
    handle.OnPrintOut(handle, "%-18s %17d\n", "TriggerSize", pstDev->u32TriggerSize);
    handle.OnPrintOut(handle, "%-18s %17llu\n", "IrqTriggerUs", pstDev->u64TriggerUs);
    handle.OnPrintOut(handle, "%-18s %17lld\n", "CurIrqTriggerUs", s64TriggerUs);
    handle.OnPrintOut(handle, "%-18s %17d\n", "TriggerIsrCnt", CamOsAtomicRead(&pstDev->u32TriggerIsrCnt));
    handle.OnPrintOut(handle, "%-18s %17d\n", "XrunIsrCnt", CamOsAtomicRead(&pstDev->u32XrunIsrCnt));
}

static void _MI_AI_DEBUG_DumpDmaState(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, _MI_AI_DevImplStatus_t *pstDev)
{
    _MI_AI_ModRefOps_t *pstOps = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    MI_U32 u32BusySize         = 0;
    char szIf[16];
    MI_U32 i;

    pstOps->MhalGetCurrDataLen(u8DevId, &u32BusySize);
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "| dma setting State                                        |\n");
    handle.OnPrintOut(handle, AUDIO_LINE);
    handle.OnPrintOut(handle, "%-18s %17d\n", "DmaBufSize", pstDev->u32DmaBufSize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "DmaBusySize", u32BusySize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "DmaFreeSize", pstDev->u32DmaBufSize - u32BusySize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "TmpBufSize", pstDev->u32TmpBufSize);
    handle.OnPrintOut(handle, "%-18s %17d\n", "MhalChnCnt", pstDev->u8MhalChnCnt);
    handle.OnPrintOut(handle, "%-18s %17d\n", "MiChnGrpCnt", pstDev->u8ChnGrpCnt);
    handle.OnPrintOut(handle, "%-18s %17lld\n", "ReadCountFromMhal", pstDev->u64ReadDataFromMhalCount);
    for (i = 0; i < pstDev->u8MhalChnCnt / 2 && i < ARRAY_SIZE(pstDev->aenAiIfs); i++)
    {
        CamOsMemset(szIf, 0, sizeof(szIf));
        pstOps->IfToStr(pstDev->aenAiIfs[i], szIf, sizeof(szIf));
        handle.OnPrintOut(handle, "%-18s %17d  >%-17s\n", "If Slot", i, szIf);
    }
    if (pstDev->enEchoAmount != E_MI_AI_ECHO_NONE)
    {
        handle.OnPrintOut(handle, "%-18s %17d %17d\n", "Echo Gain", pstDev->as16EchoDpgaGain[0], pstDev->as16EchoDpgaGain[1]);
    }
}

static MI_S32 _MI_AI_DEBUG_DumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;

    DBG_BANNER(handle, '=', "\033[1;31mStart AI Dev%d Attr\033[0m", u8DevId);
    _MI_AI_DEBUG_DumpAttr(handle, pstDev);
    _MI_AI_DEBUG_DumpRunState(handle, pstDev);
    _MI_AI_DEBUG_DumpDmaState(handle, u8DevId, pstDev);
    _MI_AI_DEBUG_DumpIfs(handle, pstDev);
    DBG_BANNER_WIDTH(handle, 94, '=', "\033[1;31mEnd AI Dev%d Attr\033[0m", u8DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_DumpChannelAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pstChnGrp;
    MI_U32 u32ChnCnt;
    MI_U32 i;
    MI_U32 j;

    u32ChnCnt = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(pstDev->stDevAttr.enSoundMode);
    u32ChnCnt = min_t(MI_U32, u32ChnCnt, ARRAY_SIZE(pstChnGrp->abMutes));
    for (i = 0; i < pstDev->u8ChnGrpCnt && i < ARRAY_SIZE(pstDev->astChnGrpImplStatus); i++)
    {
        pstChnGrp = &pstDev->astChnGrpImplStatus[i];
        DBG_BANNER(handle, '=', "\033[1;31mStart AI ChnGrp%d info\033[0m", i);
        handle.OnPrintOut(handle, "%-18s %17d\n", "ChnGrpId", i);
        handle.OnPrintOut(handle, "%-18s %17d\n", "bEnable", pstChnGrp->u8RefCnt != 0);
        handle.OnPrintOut(handle, "%-18s %17lld\n", "ReadFrameCount", pstChnGrp->u64ReadTotalFrmCnt);
        handle.OnPrintOut(handle, "%-18s %17d\n", "OutputPortBufSize", pstDev->u32ChnGrpBufSize);
        handle.OnPrintOut(handle, "%-18s\n", "Mute Status:");
        for (j = 0; j < u32ChnCnt; j++)
        {
            handle.OnPrintOut(handle, "%s%-14d %17d\n", "Mute", j, pstChnGrp->abMutes[j]);
        }
        handle.OnPrintOut(handle, "%-18s\n", "Dpga Gain:");
        for (j = 0; j < u32ChnCnt; j++)
        {
            handle.OnPrintOut(handle, "%s%-9d %17d\n", "Dpga Gain", j, pstChnGrp->as16DpgaGain[j]);
        }
        DBG_BANNER(handle, '=', "\033[1;31mEnd AI ChnGrp%d info\033[0m", i);
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_AI_DEBUG_ParseIf(const char *szText, MI_U32 *pu32If)
{
    return MI_DEBUG_ParseNum(szText, E_MI_AI_IF_SPDIF_A, pu32If) && *pu32If != E_MI_AI_IF_NONE;
}

static MI_BOOL _MI_AI_DEBUG_ParseI2s(const char *szText, MI_AI_If_e *penIf)
{
    if (strncmp(szText, "I2S_", 4) || szText[4] < 'A' || szText[4] >= 'A' + AI_I2S_NUM || szText[5])
    {
        return FALSE;
    }
    *penIf = E_MI_AI_IF_I2S_A_01 + (szText[4] - 'A') * AI_I2S_IF_NUM;
    return TRUE;
}

static MI_S32 _MI_AI_DEBUG_SetIfGain(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_IMPL_IfInfo_t *pstIf;
    MI_S32 s32Right;
    MI_S32 s32Left;
    MI_U32 u32If;

    if (!_MI_AI_DEBUG_ParseIf((char *)argv[1], &u32If) || !MI_DEBUG_ParseInt((char *)argv[2], S16_MIN, S16_MAX, &s32Left)
        || !MI_DEBUG_ParseInt((char *)argv[3], S16_MIN, S16_MAX, &s32Right))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_inf_gain");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetIfGain(u32If, s32Left, s32Right) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI AI device %d failed to set inf gain.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstIf                      = &(*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u32If];
    pstIf->stGain.s16LeftGain  = s32Left;
    pstIf->stGain.s16RightGain = s32Right;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_SetIfMute(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, 1};
    _MI_AI_IMPL_IfInfo_t *pstIf;
    MI_U32 au32Mute[ARRAY_SIZE(au32Max)];
    MI_U32 u32If;

    if (!_MI_AI_DEBUG_ParseIf((char *)argv[1], &u32If) || !MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Mute))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_inf_mute");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetIfMute(u32If, au32Mute[0], au32Mute[1]) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI AI device %d failed to set inf mute.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstIf                    = &(*(*g_pstAiModRefDbgParam)->pIfImplInfo)[u32If];
    pstIf->stMute.bLeftMute  = au32Mute[0];
    pstIf->stMute.bRightMute = au32Mute[1];
    return MI_SUCCESS;
}

static MI_BOOL _MI_AI_DEBUG_ParseChn(const _MI_AI_DevImplStatus_t *pstDev, MI_U8 **argv, MI_U32 *pu32Grp, MI_U32 *pu32Idx, MI_U32 *pu32Chn)
{
    MI_U32 u32ChnCnt = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->SoundModeToChannelCount(pstDev->stDevAttr.enSoundMode);

    if (!_MI_AI_DEBUG_IsAttached(pstDev) || !MI_DEBUG_ParseNum((char *)argv[0], U8_MAX, pu32Grp)
        || !MI_DEBUG_ParseNum((char *)argv[1], ARRAY_SIZE(pstDev->astChnGrpImplStatus[0].abMutes) - 1, pu32Idx))
    {
        return FALSE;
    }
    if (*pu32Grp >= pstDev->u8ChnGrpCnt || *pu32Grp >= ARRAY_SIZE(pstDev->astChnGrpImplStatus) || *pu32Idx >= u32ChnCnt)
    {
        return FALSE;
    }
    *pu32Chn = *pu32Grp * u32ChnCnt + *pu32Idx;
    return TRUE;
}

static MI_S32 _MI_AI_DEBUG_SetEchoGain(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, _MI_AI_DevImplStatus_t *pstDev, MI_U32 u32Idx,
                                       MI_S32 s32Gain)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(pstDev->aenAiIfs); i++)
    {
        if (pstDev->aenAiIfs[i] == E_MI_AI_IF_ECHO_A)
        {
            break;
        }
    }
    if (i == ARRAY_SIZE(pstDev->aenAiIfs))
    {
        handle.OnPrintOut(handle, "MI AI device %d does not attach echo interface.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaGain(u8DevId, i * 2 + u32Idx, s32Gain) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI AI device %d failed to set echo dpga gain.\n", u8DevId);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstDev->as16EchoDpgaGain[u32Idx] = s32Gain;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_SetDpgaGain(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32EchoMax[] = {AI_ECHO_CHN_GRP, 1};
    _MI_AI_DevImplStatus_t *pstDev    = pUsrData;
    MI_U32 au32Echo[ARRAY_SIZE(au32EchoMax)];
    MI_S32 s32Gain;
    MI_U32 u32Grp;
    MI_U32 u32Idx;
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseInt((char *)argv[3], AUDIO_GAIN_MIN, AUDIO_GAIN_MAX, &s32Gain))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_dpga_gain");
    }
    if (_MI_AI_DEBUG_IsAttached(pstDev) && !strcmp((char *)argv[1], "255")
        && MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32EchoMax), au32EchoMax, au32Echo))
    {
        return _MI_AI_DEBUG_SetEchoGain(handle, u8DevId, pstDev, au32Echo[1], s32Gain);
    }
    if (!_MI_AI_DEBUG_ParseChn(pstDev, &argv[1], &u32Grp, &u32Idx, &u32Chn))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_dpga_gain");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaGain(u8DevId, u32Chn, s32Gain) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga gain.\n", u8DevId, u32Grp, u32Idx);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstDev->astChnGrpImplStatus[u32Grp].as16DpgaGain[u32Idx] = s32Gain;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_SetDpgaMute(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_BOOL bMute;
    MI_U32 u32Grp;
    MI_U32 u32Idx;
    MI_U32 u32Chn;

    if (!_MI_AI_DEBUG_ParseChn(pstDev, &argv[1], &u32Grp, &u32Idx, &u32Chn) || !MI_DEBUG_ParseOnOff((char *)argv[3], &bMute))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_dpga_mute");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalDpgaMute(u8DevId, u32Chn, bMute) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga mute.\n", u8DevId, u32Grp, u32Idx);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    pstDev->astChnGrpImplStatus[u32Grp].abMutes[u32Idx] = bMute;
    return MI_SUCCESS;
}

static MI_AUDIO_SampleRate_e _MI_AI_DEBUG_FindSampleRate(MI_AI_If_e enIf)
{
    _MI_AI_DevImplStatus_t *pstDev = (*g_pstAiModRefDbgParam)->pDevImplStatus;
    MI_U32 i;
    MI_U32 j;

    for (i = 0; i < AI_DEV_NUM; i++)
    {
        for (j = 0; j < ARRAY_SIZE(pstDev[i].aenAiIfs); j++)
        {
            if (pstDev[i].aenAiIfs[j] == enIf)
            {
                return pstDev[i].stDevAttr.enSampleRate;
            }
        }
    }
    return E_MI_AUDIO_SAMPLE_RATE_8000;
}

static MI_S32 _MI_AI_DEBUG_SinGen(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {AI_SINGEN_I2S_RX_A, 1};
    _MI_AI_ModRefOps_t *pstOps    = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_AUDIO_SampleRate_e enRate;
    MI_S32 s32Gain = 0;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val)
        || (argc > 3 && !MI_DEBUG_ParseInt((char *)argv[3], S8_MIN, S8_MAX, &s32Gain)))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "singen");
    }
    switch (au32Val[0])
    {
        case AI_SINGEN_DEV0:
            enRate = (*g_pstAiModRefDbgParam)->pDevImplStatus[0].stDevAttr.enSampleRate;
            break;
        case AI_SINGEN_ADC_AB:
            enRate = _MI_AI_DEBUG_FindSampleRate(E_MI_AI_IF_ADC_AB);
            break;
        case AI_SINGEN_I2S_RX_A:
            enRate = _MI_AI_DEBUG_FindSampleRate(E_MI_AI_IF_I2S_A_01);
            break;
        default:
            return _MI_AI_DEBUG_Illegal(handle, u8DevId, "singen");
    }
    s32Ret = au32Val[1] ? pstOps->MhalSineGenStart(au32Val[0], enRate, s32Gain) : pstOps->MhalSineGenStop(au32Val[0]);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AI_DEBUG_Illegal(handle, u8DevId, "singen");
}

static MI_S32 _MI_AI_DEBUG_DumpMiChn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_ModRefOps_t *pstOps     = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pstChnGrp;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Grp;
    MI_BOOL bOn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], ARRAY_SIZE(pstDev->astChnGrpImplStatus) - 1, &u32Grp)
        || !MI_DEBUG_ParseOnOff((char *)argv[3], &bOn) || !_MI_AI_DEBUG_IsAttached(pstDev) || u32Grp >= pstDev->u8ChnGrpCnt)
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "dump_mi_chn");
    }
    pstChnGrp = &pstDev->astChnGrpImplStatus[u32Grp];
    CamOsRwsemDownWrite(&pstDev->stMiChnGrpFileLock);
    if (bOn != pstChnGrp->bDumpMiChnEnable)
    {
        s32Ret = bOn ? pstOps->OpenDumpMiChnFile(pstDev, u32Grp, (char *)argv[2]) : pstOps->CloseDumpMiChnFile(pstDev, u32Grp);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnGrp->bDumpMiChnEnable = bOn;
        }
    }
    CamOsRwsemUpWrite(&pstDev->stMiChnGrpFileLock);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AI_DEBUG_Illegal(handle, u8DevId, "dump_mi_chn");
}

static MI_S32 _MI_AI_DEBUG_DumpMhalChn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_ModRefOps_t *pstOps     = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_S32 s32Ret                  = MI_SUCCESS;
    MI_BOOL bOn;

    if (!MI_DEBUG_ParseOnOff((char *)argv[2], &bOn) || !_MI_AI_DEBUG_IsAttached(pstDev))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "dump_mhal_chn");
    }
    CamOsRwsemDownWrite(&pstDev->stMhalChnFileLock);
    if (bOn != pstDev->bDumpMhalChnEnable)
    {
        s32Ret = bOn ? pstOps->OpenAllDumpMhalChnFile(pstDev, (char *)argv[1]) : pstOps->CloseAllDumpMhalChnFile(pstDev);
        if (s32Ret == MI_SUCCESS)
        {
            pstDev->bDumpMhalChnEnable = bOn;
        }
    }
    CamOsRwsemUpWrite(&pstDev->stMhalChnFileLock);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AI_DEBUG_Illegal(handle, u8DevId, "dump_mhal_chn");
}

static MI_S32 _MI_AI_DEBUG_SetI2sSwap(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, 1, 1, 1};
    MI_U32 au32Swap[ARRAY_SIZE(au32Max)];
    MI_AI_If_e enIf;

    if (!_MI_AI_DEBUG_ParseI2s((char *)argv[1], &enIf) || !MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32Max), au32Max, au32Swap))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_i2s_dynamic_swap");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetI2sRxChSwap(enIf, au32Swap[0], au32Swap[1], au32Swap[2], au32Swap[3]) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_SetI2sTiming(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AUDIO_I2sInteConfig_t *pstCfg;
    MI_AI_If_e enIf;
    MI_BOOL bOn;
    MI_S32 s32Set;

    if (!_MI_AI_DEBUG_ParseI2s((char *)argv[1], &enIf) || !MI_DEBUG_ParseOnOff((char *)argv[4], &bOn))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_i2s_timing");
    }
    if ((*(*g_pstAiModRefDbgParam)->pIfImplInfo)[enIf].eIfStatus != E_MI_AI_IF_STATUS_UNINIT)
    {
        handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_SetI2SConfig)----After open AI device, before set I2S config.\n");
        return MI_AI_ERR_BUSY;
    }
    s32Set = (*g_pstAiModRefDbgParam)->pstAiProcfsOps->I2sIfToI2sSet(enIf);
    if (s32Set < 0 || s32Set >= AI_I2S_NUM)
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_i2s_timing");
    }
    pstCfg = &(*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[s32Set].stInteCfg;
    if (!MI_DEBUG_SetI2sTiming(g_astAiI2sTiming, ARRAY_SIZE(g_astAiI2sTiming), &argv[2], pstCfg))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_i2s_timing");
    }
    pstCfg->bDetailNeed = bOn;
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_SetDmicShareClk(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_BOOL bShare;

    if (pstDev->eDevStatus != E_MI_AI_STATUS_OPENED)
    {
        handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open, MI_AI_AttachIf)\n");
        return MI_AI_ERR_NOT_PERM;
    }
    if (!MI_DEBUG_ParseOnOff((char *)argv[1], &bShare))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_dmic_share_i2s_clk");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetDmicShareI2sClk(bShare) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_SetMicHpf(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const struct
    {
        const char *szName;
        MI_AI_If_e enIf;
    } astMic[] = {{"ADC_AB", E_MI_AI_IF_ADC_AB}, {"ADC_CD", E_MI_AI_IF_ADC_CD}, {"DMIC_A", E_MI_AI_IF_DMIC_A_01}};
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_U32 u32Freq;
    MI_U32 i;

    if (pstDev->eDevStatus != E_MI_AI_STATUS_OPENED)
    {
        handle.OnPrintOut(handle, "OPPORTUNITY:(MI_AI_Open)\n");
        return MI_AI_ERR_NOT_PERM;
    }
    for (i = 0; i < ARRAY_SIZE(astMic) && strcmp((char *)argv[1], astMic[i].szName); i++)
    {
    }
    if (i == ARRAY_SIZE(astMic) || !MI_DEBUG_ParseNum((char *)argv[2], U16_MAX, &u32Freq))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "set_mic_hpf");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalSetMicHpf(astMic[i].enIf, u32Freq) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_AdjustSample(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Power;
    MI_S32 s32Rate;

    if (!MI_DEBUG_ParseInt((char *)argv[1], S32_MIN, S32_MAX, &s32Rate)
        || !MI_DEBUG_ParseNum((char *)argv[2], AUDIO_POWER_MAX, &u32Power))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "adjust_sample");
    }
    if ((*g_pstAiModRefDbgParam)->pstAiProcfsOps->MhalAiAdjustRate(u8DevId, s32Rate, u32Power) != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "MI_AI failed to call MHAL.\n");
        return MI_AI_ERR_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astAiCmd[] = {
    {"set_inf_gain", "[If] [LeftGain] [RightGain], If: ADC_AB(1), ADC_CD(2), DMIC_A_01(3), DMIC_A_23(4), DMIC_A_45(39)", 3,
     _MI_AI_DEBUG_SetIfGain},
    {"set_inf_mute", "[If] [LeftMute] [RightMute], If as in set_inf_gain", 3, _MI_AI_DEBUG_SetIfMute},
    {"set_dpga_gain", "[ChnGrpId, 255 for echo] [ChnId] [Gain -127..128]", 3, _MI_AI_DEBUG_SetDpgaGain},
    {"set_dpga_mute", "[ChnGrpId] [ChnId] [Mute]", 3, _MI_AI_DEBUG_SetDpgaMute},
    {"singen", "[SinGen Index: Device0(0), ADC_AB(11), I2S_RX_A(13)] [Enable] [Gain -128..127, default 0]", 2, _MI_AI_DEBUG_SinGen},
    {"dump_mi_chn", "[ChnGrpId] [Path] [ON/on/1, OFF/off/0]", 3, _MI_AI_DEBUG_DumpMiChn},
    {"dump_mhal_chn", "[Path] [ON/on/1, OFF/off/0]", 2, _MI_AI_DEBUG_DumpMhalChn},
    {"set_i2s_dynamic_swap", "[I2S_A..I2S_D] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8], after MI_AI_Open", 5, _MI_AI_DEBUG_SetI2sSwap},
    {"set_i2s_timing",
     "[I2S_A..I2S_D] [--pgm 0/1, --width 0..255, --inv_bck 0/1, --inv_wck 0/1, --short_ff_mode 1/2/3] [enable], before MI_AI_SetI2SConfig", 4,
     _MI_AI_DEBUG_SetI2sTiming},
    {"set_dmic_share_i2s_clk", "[bShareClk], after MI_AI_Open, before MI_AI_AttachIf", 1, _MI_AI_DEBUG_SetDmicShareClk},
    {"set_mic_hpf", "[ADC_AB/ADC_CD/DMIC_A] [cut off freq], after MI_AI_Open", 2, _MI_AI_DEBUG_SetMicHpf},
    {"adjust_sample", "[sample_rate_offset] [power threshold 0..31]", 2, _MI_AI_DEBUG_AdjustSample},
};

static MI_S32 _MI_AI_DEBUG_ExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astAiCmd, ARRAY_SIZE(g_astAiCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stAiOps = {
    .OnDumpDevAttr     = _MI_AI_DEBUG_DumpDevAttr,
    .OnDumpChannelAttr = _MI_AI_DEBUG_DumpChannelAttr,
    .OnExecCmd         = _MI_AI_DEBUG_ExecCmd,
    .OnDbgHalInit      = HAL_AI_Debug_Init,
    .OnDbgHalDeInit    = HAL_AI_Debug_Deinit,
};

void MI_DEBUG_Ai_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_AI, "ai", &g_stAiOps, (void ***)&g_pstAiModRefDbgParam);
}

void MI_DEBUG_Ai_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AI);
    CamOsPrintf("mi ai debug deinit success\n");
}
