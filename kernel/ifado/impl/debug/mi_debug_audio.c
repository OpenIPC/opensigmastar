#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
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
    [E_MI_AUDIO_BIT_WIDTH_32] = "32bit",
};

const char *MI_DEBUG_AudioFormatName(MI_AUDIO_Format_e enFormat)
{
    return enFormat == E_MI_AUDIO_FORMAT_PCM_S16_LE ? "S16_LE" : "invalid";
}

void MI_DEBUG_PrintI2s(MI_SYS_DEBUG_HANDLE_t handle, const char *szTitle, const MI_AUDIO_I2sConfig_t *pstCfg)
{
    DBG_BANNER(handle, '-', "%s", szTitle);
    handle.OnPrintOut(handle, "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
    handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n", MI_DEBUG_NAME(g_apcI2sMode, pstCfg->enMode),
                      MI_DEBUG_NAME(g_apcI2sMclk, pstCfg->enMclk), MI_DEBUG_NAME(g_apcI2sFormat, pstCfg->enFormat), pstCfg->bSyncClock,
                      pstCfg->u32TdmSlots, MI_DEBUG_NAME(g_apcBitWidth, pstCfg->enBitWidth), pstCfg->enSampleRate);
    DBG_BANNER(handle, '-', "-");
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
