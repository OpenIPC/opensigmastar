#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "../ai/mi_ai_impl_datatype.h"
#include "mi_debug.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"

#define AI_GAIN_MIN     (-60)
#define AI_GAIN_MAX     30
#define AI_ECHO_CHN_GRP 0xff
#define AI_I2S_NUM      4
#define AI_I2S_IF_NUM   8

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

static MI_S32 _MI_AI_DEBUG_Illegal(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, const char *szCmd)
{
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in %s.\n", u8DevId, szCmd);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static void _MI_AI_DEBUG_DumpIfs(MI_SYS_DEBUG_HANDLE_t handle, _MI_AI_DevImplStatus_t *pstDev)
{
    MI_U32 u32IfNum             = min_t(MI_U32, pstDev->u8MhalChnCnt / 2, ARRAY_SIZE(pstDev->aenAiIfs));
    MI_BOOL abI2sRx[AI_I2S_NUM] = {FALSE};
    char szTitle[]              = "I2S RX A";
    _MI_AI_IMPL_IfInfo_t *pstIf;
    MI_AI_If_e enIf;
    char szIf[16];
    MI_U32 i;

    for (i = 0; i < u32IfNum; i++)
    {
        enIf = pstDev->aenAiIfs[i];
        if (enIf >= E_MI_AI_IF_MAX)
        {
            continue;
        }
        CamOsMemset(szIf, 0, sizeof(szIf));
        (*g_pstAiModRefDbgParam)->pstAiProcfsOps->IfToStr(enIf, szIf, sizeof(szIf));
        pstIf = &(*(*g_pstAiModRefDbgParam)->pIfImplInfo)[enIf];
        handle.OnPrintOut(handle, "%-10s: Gain(%-4d,%-4d) Mute(%-d,%-d)\n", szIf, pstIf->stGain.s16LeftGain, pstIf->stGain.s16RightGain,
                          pstIf->stMute.bLeftMute, pstIf->stMute.bRightMute);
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
            szTitle[sizeof(szTitle) - 2] = 'A' + i;
            MI_DEBUG_PrintI2s(handle, szTitle, &(*(*g_pstAiModRefDbgParam)->pI2sRxConfig)[i].stExteCfg);
        }
    }
}

static MI_S32 _MI_AI_DEBUG_DumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_AI_ModRefOps_t *pstOps     = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    _MI_AI_DevImplStatus_t *pstDev = pUsrData;
    MI_AI_Attr_t *pstAttr          = &pstDev->stDevAttr;
    MI_U32 u32BusySize             = 0;
    MI_U64 u64PeriodUs             = 0;
    char szIf[16];
    MI_U32 i;

    pstOps->MhalGetCurrDataLen(u8DevId, &u32BusySize);
    if (pstAttr->enSampleRate)
    {
        u64PeriodUs = (MI_U64)pstAttr->u32PeriodSize * 1000000 / pstAttr->enSampleRate;
    }
    DBG_BANNER(handle, '=', "Start AI Dev%d Attr", u8DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  Interleaved  PeriodSize  PeriodToUs\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-11d  %-10d  %-10llu\n\n", MI_DEBUG_NAME(g_apcAiStatus, pstDev->eDevStatus),
                      MI_DEBUG_AudioFormatName(pstAttr->enFormat), MI_DEBUG_NAME(g_apcAiSoundMode, pstAttr->enSoundMode),
                      pstAttr->enSampleRate, pstAttr->bInterleaved, pstAttr->u32PeriodSize, u64PeriodUs);
    handle.OnPrintOut(handle, "Interrupt  TriggerSize  IrqTriggerUs  CurIrqTriggerUs  TriggerIsrCnt  XrunIsrCnt\n");
    handle.OnPrintOut(handle, "%-9s  %-11d  %-12llu  %-15lld  %-13d  %-10d\n\n", pstDev->bUsedDmaInterrupt ? "wdma-irq" : "hw-timer",
                      pstDev->u32TriggerSize, pstDev->u64TriggerUs,
                      (MI_S64)CamOsTimeDiff(&pstDev->stLastMonotonicTime, &pstDev->stCurMonotonicTime, CAM_OS_TIME_DIFF_US),
                      CamOsAtomicRead(&pstDev->u32TriggerIsrCnt), CamOsAtomicRead(&pstDev->u32XrunIsrCnt));
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d\n\n", pstDev->u32DmaBufSize, u32BusySize, pstDev->u32DmaBufSize - u32BusySize,
                      pstDev->u32TmpBufSize);
    handle.OnPrintOut(handle, "MhalChnCnt  MiChnGrpCnt  ReadCountFromMhal\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-17lld\n\n", pstDev->u8MhalChnCnt, pstDev->u8ChnGrpCnt, pstDev->u64ReadDataFromMhalCount);
    for (i = 0; i < pstDev->u8MhalChnCnt / 2 && i < ARRAY_SIZE(pstDev->aenAiIfs); i++)
    {
        CamOsMemset(szIf, 0, sizeof(szIf));
        pstOps->IfToStr(pstDev->aenAiIfs[i], szIf, sizeof(szIf));
        handle.OnPrintOut(handle, "If Slot[%d]: %s\n", i, szIf);
    }
    handle.OnPrintOut(handle, "\n");
    if (pstDev->enEchoAmount != E_MI_AI_ECHO_NONE)
    {
        handle.OnPrintOut(handle, "Echo Gain:\n");
        handle.OnPrintOut(handle, "(%-4d, %-4d)\n\n", pstDev->as16EchoDpgaGain[0], pstDev->as16EchoDpgaGain[1]);
    }
    _MI_AI_DEBUG_DumpIfs(handle, pstDev);
    DBG_BANNER(handle, '=', "End AI Dev%d Attr", u8DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_DEBUG_DumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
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
        DBG_BANNER(handle, '=', "Start AI ChnGrp%d info", i);
        handle.OnPrintOut(handle, "ChnGrpId  bEnable  ReadFrameCount  OutputPortBufSize\n");
        handle.OnPrintOut(handle, "%-8d  %-7d  %-14lld  %-17d\n", i, pstChnGrp->u8RefCnt != 0, pstChnGrp->u64ReadTotalFrmCnt,
                          pstDev->u32ChnGrpBufSize);
        handle.OnPrintOut(handle, "Mute Status:\n");
        for (j = 0; j < u32ChnCnt; j++)
        {
            handle.OnPrintOut(handle, "Mute[%d]: %d\n", j, pstChnGrp->abMutes[j]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "Dpga Gain:\n");
        for (j = 0; j < u32ChnCnt; j++)
        {
            handle.OnPrintOut(handle, "Dpga Gain[%d]: %d\n", j, pstChnGrp->as16DpgaGain[j]);
        }
        DBG_BANNER(handle, '=', "End AI ChnGrp%d info", i);
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_AI_DEBUG_ParseIf(const char *szText, MI_U32 *pu32If)
{
    return MI_DEBUG_ParseNum(szText, E_MI_AI_IF_MAX - 1, pu32If) && *pu32If != E_MI_AI_IF_NONE;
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

static MI_S32 _MI_AI_DEBUG_SetIfGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_SetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_SetEchoGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, _MI_AI_DevImplStatus_t *pstDev, MI_U32 u32Idx,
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
        handle.OnPrintOut(handle, "MI AI device %d has no echo interface.\n", u8DevId);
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

static MI_S32 _MI_AI_DEBUG_SetDpgaGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32EchoMax[] = {AI_ECHO_CHN_GRP, 1};
    _MI_AI_DevImplStatus_t *pstDev    = pUsrData;
    MI_U32 au32Echo[ARRAY_SIZE(au32EchoMax)];
    MI_S32 s32Gain;
    MI_U32 u32Grp;
    MI_U32 u32Idx;
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseInt((char *)argv[3], AI_GAIN_MIN, AI_GAIN_MAX, &s32Gain))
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

static MI_S32 _MI_AI_DEBUG_SetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_SinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {0, 1};
    _MI_AI_ModRefOps_t *pstOps    = (*g_pstAiModRefDbgParam)->pstAiProcfsOps;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return _MI_AI_DEBUG_Illegal(handle, u8DevId, "singen");
    }
    s32Ret = au32Val[1] ? pstOps->MhalSineGenStart(au32Val[0], (*g_pstAiModRefDbgParam)->pDevImplStatus[au32Val[0]].stDevAttr.enSampleRate)
                        : pstOps->MhalSineGenStop(au32Val[0]);
    return s32Ret == MI_SUCCESS ? MI_SUCCESS : _MI_AI_DEBUG_Illegal(handle, u8DevId, "singen");
}

static MI_S32 _MI_AI_DEBUG_DumpMiChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_DumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_SetI2sSwap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_SetI2sTiming(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static MI_S32 _MI_AI_DEBUG_SetDmicShareClk(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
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

static const MI_DEBUG_Cmd_t g_astAiCmd[] = {
    {"set_inf_gain", "[If] [LeftGain] [RightGain], If: ADC_AB(1), ADC_CD(2), DMIC_A_01(3), DMIC_A_23(4), DMIC_A_45(39)", 3,
     _MI_AI_DEBUG_SetIfGain},
    {"set_inf_mute", "[If] [LeftMute] [RightMute], If as in set_inf_gain", 3, _MI_AI_DEBUG_SetIfMute},
    {"set_dpga_gain", "[ChnGrpId, 255 for echo] [ChnId] [Gain -60..30]", 3, _MI_AI_DEBUG_SetDpgaGain},
    {"set_dpga_mute", "[ChnGrpId] [ChnId] [Mute]", 3, _MI_AI_DEBUG_SetDpgaMute},
    {"singen", "[SinGen Index 0] [Enable]", 2, _MI_AI_DEBUG_SinGen},
    {"dump_mi_chn", "[ChnGrpId] [Path] [ON/on/1, OFF/off/0]", 3, _MI_AI_DEBUG_DumpMiChn},
    {"dump_mhal_chn", "[Path] [ON/on/1, OFF/off/0]", 2, _MI_AI_DEBUG_DumpMhalChn},
    {"set_i2s_dynamic_swap", "[I2S_A..I2S_D] [bSwap_0_2] [bSwap_0_4] [bSwap_L_R] [bSwap_0_8], after MI_AI_Open", 5, _MI_AI_DEBUG_SetI2sSwap},
    {"set_i2s_timing",
     "[I2S_A..I2S_D] [--pgm 0/1, --width 0..255, --inv_bck 0/1, --inv_wck 0/1, --short_ff_mode 1/2/3] [enable], before MI_AI_SetI2SConfig", 4,
     _MI_AI_DEBUG_SetI2sTiming},
    {"set_dmic_share_i2s_clk", "[bShareClk], after MI_AI_Open, before MI_AI_AttachIf", 1, _MI_AI_DEBUG_SetDmicShareClk},
};

static MI_S32 _MI_AI_DEBUG_ExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astAiCmd, ARRAY_SIZE(g_astAiCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stAiOps = {
    .OnDumpDevAttr     = _MI_AI_DEBUG_DumpDevAttr,
    .OnDumpChannelAttr = _MI_AI_DEBUG_DumpChannelAttr,
    .OnExecCmd         = _MI_AI_DEBUG_ExecCmd,
};

void MI_DEBUG_Ai_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_AI, "ai", &g_stAiOps, (void ***)&g_pstAiModRefDbgParam);
}

void MI_DEBUG_Ai_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_AI);
}
