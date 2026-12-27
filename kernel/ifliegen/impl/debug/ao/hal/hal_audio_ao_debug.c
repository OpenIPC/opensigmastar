#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "hal_debug.h"
#include "mhal_audio.h"
#include "mi_ao_impl_datatype.h"
#include "mi_debug.h"
#include "mi_debug_ao.h"
#include "mi_debug_audio.h"
#include "mi_debug_util.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define AO_RDMA_NUM     3
#define AO_SRC_DMA_NUM  6
#define AO_DTS_LINE_LEN 80
#define AO_DTS_ARG_NUM  2

static const char *const g_apcSrcRdma[] = {"RDMA_0_L", "RDMA_0_R", "RDMA_1_L", "RDMA_1_R", "RDMA_2_L", "RDMA_2_R"};

static const char *const g_apcSrcMix[] = {[1] = "SRC1_L", [2] = "SRC1_R", [3] = "SRC2_L", [4] = "SRC2_R"};

static void _HAL_AUDIO_AO_ShowRdma(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg)
{
    MHAL_AUDIO_DebugDmaConfig_t *pstDma;
    MHAL_AUDIO_DebugMsg_t stMsg;
    MI_U32 i;

    CamOsMemset(&stMsg, 0, sizeof(stMsg));
    pstDma = &stMsg.stDmaConfig;
    CamProcSeqPrintf(m, "\033[1;31m-------------------------------------------RDMA INFO"
                        "------------------------------------------------------\n\033[0m");
    for (i = 0; i < AO_RDMA_NUM; i++)
    {
        pstDma->u32DmaId = i;
        pfnMsg(E_MHAL_DEBUG_MODULE_RDMA, E_MHAL_DEBUG_MSG_GET, &stMsg);
        if (!pstDma->bIsActive)
        {
            continue;
        }
        CamProcSeqPrintf(m, AUDIO_LINE);
        CamProcSeqPrintf(m, "| rdma%d info                                               |\n", i);
        CamProcSeqPrintf(m, AUDIO_LINE);
        CamProcSeqPrintf(m, "%-20s %20d\n", "dma_size", pstDma->u32BufferSize);
        CamProcSeqPrintf(m, "%-20s %20d\n", "read_pos", pstDma->u32ReadPos);
        CamProcSeqPrintf(m, "%-20s %20d\n", "write_pos", pstDma->u32WritePos);
        CamProcSeqPrintf(m, "%-20s %19d  (%d%%)\n", "levelcnt", pstDma->u32LevelCnt, MI_DEBUG_GetDmaLevel(pstDma));
        CamProcSeqPrintf(m, "%-20s %20d\n", "local_empty_cnt", pstDma->u32LocalFifoCnt);
        CamProcSeqPrintf(m, "%-20s %20d\n", "xrun_irq_cnt", pstDma->u32XrunIrqCnt);
        CamProcSeqPrintf(m, "%-20s %20d\n", "period_irq_cnt", pstDma->u32PeriodIrqCnt);
        CamProcSeqPrintf(m, "\n");
    }
    CamProcSeqPrintf(m, "\n");
}

static void _HAL_AUDIO_AO_ShowDts(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg)
{
    MHAL_AUDIO_DebugMsg_t stMsg;

    CamProcSeqPrintf(m, AUDIO_LINE);
    CamProcSeqPrintf(m, "| DTS INFO                                                 |\n");
    CamProcSeqPrintf(m, AUDIO_LINE);
    CamOsMemset(&stMsg, 0, sizeof(stMsg));
    pfnMsg(E_MHAL_DEBUG_MODULE_DTS, E_MHAL_DEBUG_MSG_GET, &stMsg);
    CamProcSeqPrintf(m, "%-20s %20s\n", "keep_dac_on", MI_DEBUG_AudioSwitchName(stMsg.stDtsConfig.bKeepDacOn));
}

static void _HAL_AUDIO_AO_ShowSrc(CamProcSeqFile_t *m, MI_DEBUG_AudioMsg_t pfnMsg)
{
    MHAL_AUDIO_DebugSrcConfig_t *pstSrc;
    MHAL_AUDIO_DebugMsg_t stMsg;
    MI_U32 i;

    pstSrc = &stMsg.stSrcConfig;
    CamProcSeqPrintf(m, AUDIO_LINE);
    CamProcSeqPrintf(m, "| SRC PATH INFO                                            |\n");
    CamProcSeqPrintf(m, AUDIO_LINE);
    for (i = 0; i < AO_SRC_DMA_NUM * 2; i++)
    {
        CamOsMemset(&stMsg, 0, sizeof(stMsg));
        pstSrc->u32DmaId = i / 2;
        pstSrc->lsLeft   = !(i % 2);
        pfnMsg(E_MHAL_DEBUG_MODULE_SRC, E_MHAL_DEBUG_MSG_GET, &stMsg);
        if (pstSrc->nSrcUse)
        {
            CamProcSeqPrintf(m, "%s%s%s%s%s\n", AUDIO_HAL_NAME(g_apcSrcRdma, i), "------->",
                             AUDIO_HAL_NAME(g_apcSrcMix, (MI_U32)pstSrc->nMixFrom), "------->",
                             AUDIO_HAL_NAME(g_apcSrcMix, (MI_U32)pstSrc->nMixTo));
        }
    }
}

static void _HAL_AUDIO_AO_ShowStatus(CamProcSeqFile_t *m, void *v)
{
    MI_DEBUG_AudioMsg_t pfnMsg;

    if (!g_pstAoModRefDbgParam || !*g_pstAoModRefDbgParam || !(*g_pstAoModRefDbgParam)->pstMhalAudioAoDebugApi)
    {
        return;
    }
    pfnMsg = (*g_pstAoModRefDbgParam)->pstMhalAudioAoDebugApi->pMHAL_AUDIO_Debug_Msg_Proc;
    _HAL_AUDIO_AO_ShowRdma(m, pfnMsg);
    MI_DEBUG_ShowAudioClock(m, pfnMsg);
    MI_DEBUG_ShowAudioI2s(m, pfnMsg, FALSE);
    _HAL_AUDIO_AO_ShowDts(m, pfnMsg);
    _HAL_AUDIO_AO_ShowSrc(m, pfnMsg);
}

static void _HAL_AUDIO_AO_WriteDts(char *pBuf, int nLen, void *v)
{
    char *apcArg[AO_DTS_ARG_NUM];
    char szLine[AO_DTS_LINE_LEN];
    MI_U32 u32Val;
    MI_S32 s32Ret;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg) || !MI_DEBUG_ParseNum(apcArg[1], U32_MAX, &u32Val))
    {
        CamOsPrintf("please enter key and value\n");
        return;
    }
    if (!g_pstAoModRefDbgParam || !*g_pstAoModRefDbgParam || !(*g_pstAoModRefDbgParam)->pstAoProcfsOps)
    {
        return;
    }
    s32Ret = (*g_pstAoModRefDbgParam)->pstAoProcfsOps->MhalSetDtsValue(apcArg[0], u32Val);
    CamOsPrintf("set[%s] -> [%d] , Ret=%d\n", apcArg[0], u32Val, s32Ret);
}

static const MI_DEBUG_ProcFile_t g_astAoHalFiles[] = {
    {"hw_statue", _HAL_AUDIO_AO_ShowStatus, _HAL_AUDIO_AO_WriteDts},
};

static MI_DEBUG_ProcDir_t g_stAoHalDir = MI_DEBUG_PROC_DIR(g_astAoHalFiles);

void HAL_AO_Debug_Init(void)
{
    MI_DEBUG_CreateFiles(&g_stAoHalDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_AO));
}

void HAL_AO_Debug_Deinit(void)
{
    MI_DEBUG_RemoveFiles(&g_stAoHalDir);
}
