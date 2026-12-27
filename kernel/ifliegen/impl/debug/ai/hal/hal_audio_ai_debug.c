#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "hal_debug.h"
#include "mhal_audio.h"
#include "mi_ai_impl_datatype.h"
#include "mi_debug.h"
#include "mi_debug_ai.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define AI_WDMA_NUM 3

static const char *const g_apcDmicBck[] = {
    [1] = "400_K",   [2] = "800_K",   [3] = "1000_K",  [4] = "1200_K",  [5] = "2000_K",  [6] = "2400_K",
    [7] = "4000_K",  [8] = "800_K",   [9] = "1600_K",  [10] = "2000_K", [11] = "2400_K", [12] = "4000_K",
    [13] = "4800_K", [14] = "8000_K", [15] = "4000_K", [16] = "4800_K",
};

static void _HAL_AUDIO_AI_ShowWdma(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg)
{
    MHAL_AUDIO_DebugDmaConfig_t *pstDma;
    MHAL_AUDIO_DebugMsg_t stMsg;
    MI_U32 i;

    CamOsMemset(&stMsg, 0, sizeof(stMsg));
    pstDma = &stMsg.stDmaConfig;
    CamProcSeqPrintf(m, "\033[1;31m---------------------------WDMA INFO------------------------\n\033[0m");
    for (i = 0; i < AI_WDMA_NUM; i++)
    {
        pstDma->u32DmaId = i;
        pfnMsg(E_MHAL_DEBUG_MODULE_WDMA, E_MHAL_DEBUG_MSG_GET, &stMsg);
        if (!pstDma->bIsActive)
        {
            continue;
        }
        CamProcSeqPrintf(m, AUDIO_LINE);
        CamProcSeqPrintf(m, "| wdma%d info                                               |\n", i);
        CamProcSeqPrintf(m, AUDIO_LINE);
        CamProcSeqPrintf(m, "%-20s %20d\n", "dma_size", pstDma->u32BufferSize);
        CamProcSeqPrintf(m, "%-20s %20d\n", "read_pos", pstDma->u32ReadPos);
        CamProcSeqPrintf(m, "%-20s %20d\n", "write_pos", pstDma->u32WritePos);
        CamProcSeqPrintf(m, "%-20s %20d   (%d%%)\n", "levelcnt", pstDma->u32LevelCnt, MI_DEBUG_GetDmaLevel(pstDma));
        CamProcSeqPrintf(m, "%-20s %20d\n", "local_full_cnt", pstDma->u32LocalFifoCnt);
        CamProcSeqPrintf(m, "%-20s %20d\n", "xrun_irq_cnt", pstDma->u32XrunIrqCnt);
        CamProcSeqPrintf(m, "%-20s %20d\n", "period_irq_cnt", pstDma->u32PeriodIrqCnt);
    }
}

static void _HAL_AUDIO_AI_ShowDts(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg)
{
    MHAL_AUDIO_DebugMsg_t stMsg;

    CamProcSeqPrintf(m, AUDIO_LINE);
    CamProcSeqPrintf(m, "| DTS INFO                                                 |\n");
    CamProcSeqPrintf(m, AUDIO_LINE);
    CamOsMemset(&stMsg, 0, sizeof(stMsg));
    pfnMsg(E_MHAL_DEBUG_MODULE_DTS, E_MHAL_DEBUG_MSG_GET, &stMsg);
    CamProcSeqPrintf(m, "%-20s %20s\n", "dmic_bck", AUDIO_HAL_NAME(g_apcDmicBck, stMsg.stDtsConfig.u64DmicBck));
    CamProcSeqPrintf(m, "%-20s %18dHZ\n", "amic0_hpf", stMsg.stDtsConfig.u32Amic0Hpf);
    CamProcSeqPrintf(m, "%-20s %18dHZ\n", "amic1_hpf", stMsg.stDtsConfig.u32Amic1Hpf);
    CamProcSeqPrintf(m, "%-20s %18dHZ\n", "dmic_hpf", stMsg.stDtsConfig.u32DmicHpf);
    CamProcSeqPrintf(m, "%-20s %20s\n", "keep_adc_on", MI_DEBUG_AudioSwitchName(stMsg.stDtsConfig.bKeepAdcOn));
}

static void _HAL_AUDIO_AI_ShowStatus(CamProcSeqFile_t *m, void *v)
{
    MI_DEBUG_AudioMsg_t pfnMsg;

    if (!g_pstAiModRefDbgParam || !*g_pstAiModRefDbgParam || !(*g_pstAiModRefDbgParam)->pstMhalAudioAiDebugApi)
    {
        return;
    }
    pfnMsg = (*g_pstAiModRefDbgParam)->pstMhalAudioAiDebugApi->pMHAL_AUDIO_Debug_Msg_Proc;
    _HAL_AUDIO_AI_ShowWdma(m, pfnMsg);
    MI_DEBUG_ShowAudioClock(m, pfnMsg);
    MI_DEBUG_ShowAudioI2s(m, pfnMsg, TRUE);
    _HAL_AUDIO_AI_ShowDts(m, pfnMsg);
}

static void _HAL_AUDIO_AI_WriteLevel(char *pBuf, int nLen, void *v)
{
    MHAL_AUDIO_InternalApi_t *pstApi;
    char *szArg = NULL;
    char szLine[16];
    MI_U32 u32Level;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, &szArg, 1) != 1 || !MI_DEBUG_ParseHex(szArg, U32_MAX, &u32Level))
    {
        CamOsPrintf("need a hexadecimal debug level\n");
        return;
    }
    pstApi = MHAL_AUDIO_GetInternalApi();
    pstApi->pMHAL_AUDIO_Set_Debug_Level(u32Level);
}

static const MI_DEBUG_ProcFile_t g_astAiHalFiles[] = {
    {"hw_statue", _HAL_AUDIO_AI_ShowStatus, _HAL_AUDIO_AI_WriteLevel},
};

static MI_DEBUG_ProcDir_t g_stAiHalDir = MI_DEBUG_PROC_DIR(g_astAiHalFiles);

void HAL_AI_Debug_Init(void)
{
    MI_DEBUG_CreateFiles(&g_stAiHalDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_AI));
}

void HAL_AI_Debug_Deinit(void)
{
    MI_DEBUG_RemoveFiles(&g_stAiHalDir);
}
