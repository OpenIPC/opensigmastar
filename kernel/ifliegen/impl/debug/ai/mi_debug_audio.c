#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mhal_audio.h"
#include "mi_aio_datatype.h"
#include "mi_debug.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"

static const char *const g_apcI2sMode[] = {
    [E_MI_AUDIO_I2S_MODE_I2S_MASTER] = "i2s-master",
    [E_MI_AUDIO_I2S_MODE_I2S_SLAVE]  = "i2s-slave",
    [E_MI_AUDIO_I2S_MODE_TDM_MASTER] = "tdm-master",
    [E_MI_AUDIO_I2S_MODE_TDM_SLAVE]  = "tdm-slave",
};

static const char *const g_apcI2sFormat[] = {
    [E_MI_AUDIO_I2S_FMT_I2S_MSB]          = "I2S-MSB",
    [E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB] = "LEFT-MSB",
};

static const char *const g_apcI2sMclk[] = {
    [E_MI_AUDIO_I2S_MCLK_0]        = "disable",  [E_MI_AUDIO_I2S_MCLK_12_288M] = "12.288M",
    [E_MI_AUDIO_I2S_MCLK_16_384M]  = "16.384M",  [E_MI_AUDIO_I2S_MCLK_18_432M] = "18.432M",
    [E_MI_AUDIO_I2S_MCLK_24_576M]  = "24.576M",  [E_MI_AUDIO_I2S_MCLK_24M]     = "24M",
    [E_MI_AUDIO_I2S_MCLK_48M]      = "48M",      [E_MI_AUDIO_I2S_MCLK_22_5792M] = "22.5792M",
    [E_MI_AUDIO_I2S_MCLK_32_768M]  = "32.768M",  [E_MI_AUDIO_I2S_MCLK_36_864M] = "36.864M",
    [E_MI_AUDIO_I2S_MCLK_49_152M]  = "49.152M",  [E_MI_AUDIO_I2S_MCLK_76_8M]   = "76.8M",
};

static const char *const g_apcBitWidth[] = {
    [E_MI_AUDIO_BIT_WIDTH_16] = "16bit",
    [E_MI_AUDIO_BIT_WIDTH_24] = "24bit",
    [E_MI_AUDIO_BIT_WIDTH_32] = "32bit",
};

static const char *const g_apcI2sAlign[] = {"i2s_align", "left_align"};

static const char *const g_apcI2sWire[] = {"6 wire", "4 wire"};

const char *MI_DEBUG_AudioFormatName(MI_AUDIO_Format_e enFormat)
{
    return enFormat == E_MI_AUDIO_FORMAT_PCM_S16_LE ? "S16_LE" : "invalid";
}

void MI_DEBUG_PrintI2s(mi_sys_DebugHandle_t handle, const MI_AUDIO_I2sConfig_t *pstCfg)
{
    handle.OnPrintOut(handle, "%-18s %17s\n", "I2sMode", MI_DEBUG_NAME(g_apcI2sMode, pstCfg->enMode));
    handle.OnPrintOut(handle, "%-18s %17s\n", "I2sMclk", MI_DEBUG_NAME(g_apcI2sMclk, pstCfg->enMclk));
    handle.OnPrintOut(handle, "%-18s %17s\n", "I2sFmt", MI_DEBUG_NAME(g_apcI2sFormat, pstCfg->enFormat));
    handle.OnPrintOut(handle, "%-18s %17d\n", "bI2sSync", pstCfg->bSyncClock);
    handle.OnPrintOut(handle, "%-18s %17d\n", "TdmSlots", pstCfg->u32TdmSlots);
    handle.OnPrintOut(handle, "%-18s %17s\n", "I2sBitWidth", MI_DEBUG_NAME(g_apcBitWidth, pstCfg->enBitWidth));
    handle.OnPrintOut(handle, "%-18s %17d\n", "I2sSampleRate", pstCfg->enSampleRate);
}

MI_BOOL MI_DEBUG_SetI2sTiming(const MI_DEBUG_I2sTiming_t *pstOptions, MI_U32 u32Num, MI_U8 **argv, void *pCfg)
{
    MI_U32 u32Val;
    MI_U32 i;

    for (i = 0; i < u32Num; i++)
    {
        if (!strcmp((char *)argv[0], pstOptions[i].szName))
        {
            if (!MI_DEBUG_ParseNum((char *)argv[1], pstOptions[i].u32Max, &u32Val))
            {
                return FALSE;
            }
            *((MI_U8 *)pCfg + pstOptions[i].u32Offset) = u32Val;
            return TRUE;
        }
    }
    return FALSE;
}

const char *MI_DEBUG_AudioSwitchName(MI_BOOL bOn)
{
    return bOn ? "enable" : "disable";
}

MI_U32 MI_DEBUG_GetDmaLevel(const MHAL_AUDIO_DebugDmaConfig_t *pstDma)
{
    return pstDma->u32BufferSize ? pstDma->u32LevelCnt * 100 / pstDma->u32BufferSize : 0;
}

void MI_DEBUG_ShowAudioClock(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg)
{
    MHAL_AUDIO_DebugMsg_t stMsg;

    CamProcSeqPrintf(m, AUDIO_LINE);
    CamProcSeqPrintf(m, "| AUDIO CLOCK INFO                                         |\n");
    CamProcSeqPrintf(m, AUDIO_LINE);
    CamOsMemset(&stMsg, 0, sizeof(stMsg));
    pfnMsg(E_MHAL_DEBUG_MODULE_CLK, E_MHAL_DEBUG_MSG_GET, &stMsg);
    CamProcSeqPrintf(m, "%-20s %20llu\n", "Aupll", stMsg.stClkConfig.u64AupllRate);
    CamProcSeqPrintf(m, "%-20s %20llu\n", "Bachpll", stMsg.stClkConfig.u64BachpllRate);
}

static void _MI_DEBUG_ShowAudioI2sConfig(CamProcSeqFile_t *m, const MHAL_AUDIO_DebugI2sConfig_t *pstCfg)
{
    CamProcSeqPrintf(m, "---------------------------i2s_rx%d info---------------------------\n", pstCfg->u8I2sId);
    CamProcSeqPrintf(m, "%-20s %20d\n", "sample_rate", pstCfg->enRate);
    CamProcSeqPrintf(m, "%-20s %20s\n", "bck_inv", MI_DEBUG_AudioSwitchName(pstCfg->bBckInv));
    CamProcSeqPrintf(m, "%-20s %20s\n", "wck_inv", MI_DEBUG_AudioSwitchName(pstCfg->bWckInv));
    CamProcSeqPrintf(m, "%-20s %20llu\n", "mclk_rate", pstCfg->u64MclkRate);
    CamProcSeqPrintf(m, "%-20s %20s\n", "swap_mode", "UNKNOWN");
    CamProcSeqPrintf(m, "%-20s %20s\n", "align_mode", AUDIO_HAL_NAME(g_apcI2sAlign, pstCfg->u32AlignMode));
    CamProcSeqPrintf(m, "%-20s %20s\n", "wire_mode", AUDIO_HAL_NAME(g_apcI2sWire, pstCfg->u32WireMode));
    CamProcSeqPrintf(m, "%-20s %20s\n", "pgm", MI_DEBUG_AudioSwitchName(pstCfg->bPgm));
    CamProcSeqPrintf(m, "%-20s %20d\n", "width", pstCfg->u32Width);
    CamProcSeqPrintf(m, "%-20s %20s\n", "ms_mode", pstCfg->bMsMode ? "SLAVE" : "MASTER");
    CamProcSeqPrintf(m, "%-20s %20d\n", "short_ff", pstCfg->bShortFF);
    CamProcSeqPrintf(m, "%-20s %20d\n", "channel", pstCfg->bChannel);
}

void MI_DEBUG_ShowAudioI2s(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg, MI_BOOL bRx)
{
    MHAL_AUDIO_DebugMsg_t stMsg;
    MI_U32 i;

    CamProcSeqPrintf(m, AUDIO_LINE);
    CamProcSeqPrintf(m, "| I2S RX INFO                                              |\n");
    CamProcSeqPrintf(m, AUDIO_LINE);
    for (i = 0; i < 2; i++)
    {
        CamOsMemset(&stMsg, 0, sizeof(stMsg));
        stMsg.stI2sConfig.bIsI2sRx = bRx;
        stMsg.stI2sConfig.u8I2sId  = i;
        pfnMsg(E_MHAL_DEBUG_MODULE_I2S, E_MHAL_DEBUG_MSG_GET, &stMsg);
        if (stMsg.stI2sConfig.bIsActive)
        {
            _MI_DEBUG_ShowAudioI2sConfig(m, &stMsg.stI2sConfig);
        }
    }
}
