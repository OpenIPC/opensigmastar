#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "drv_isp_datatype.h"
#include "drv_isp_mload.h"
#include "hal_debug.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug_util.h"
#include "mi_isp_datatype.h"
#include "mi_isp_impl_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define ISP_DEV_ID   0
#define ISP_CHN_NUM  ARRAY_SIZE(((ISP_Device_t *)0)->pChnData)
#define ISP_LINE_LEN 128
#define ISP_INTS_LEN 4096
#define ISP_MAX_ARGS 6

extern MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

static MI_ISP_ProcfsOps_t *_HAL_ISP_DEBUG_GetOps(void)
{
    return (*g_pstIspModDbgParam)->pstIspProcfsOps;
}

static void _HAL_ISP_DEBUG_IspIntsShow(CamProcSeqFile_t *m, void *pPrivData)
{
    char *pBuf = CamOsMemCalloc(1, ISP_INTS_LEN);

    if (!pBuf)
    {
        CamProcSeqPrintf(m, "fail to alloc buffer to show ints\n");
        return;
    }
    if (_HAL_ISP_DEBUG_GetOps()->OnDRV_ISP_IrqShowInts(ISP_DEV_ID, pBuf, ISP_INTS_LEN) > 0)
    {
        CamProcSeqPrintf(m, "%s\n", pBuf);
    }
    CamOsMemRelease(pBuf);
}

static void _HAL_ISP_DEBUG_NothingShow(CamProcSeqFile_t *m, void *pPrivData)
{
}

static void _HAL_ISP_DEBUG_NothingWrite(char *pBuf, int nLen, void *pPrivData)
{
}

static void _HAL_ISP_DEBUG_IspClkShow(CamProcSeqFile_t *m, void *pPrivData)
{
    _HAL_ISP_DEBUG_GetOps()->OnDRV_ISP_ClkGetClkRate(ISP_DEV_ID, m);
}

static void _HAL_ISP_DEBUG_IspClkWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_ISP_ProcfsOps_t *pstOps = _HAL_ISP_DEBUG_GetOps();
    MI_U32 u32Rate;
    MI_U32 u32Now;

    if (!MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Rate))
    {
        return;
    }
    pstOps->OnDRV_ISP_ClkSetClkRate(ISP_DEV_ID, u32Rate);
    u32Now = pstOps->OnDRV_ISP_ClkGetClkRate(ISP_DEV_ID, NULL);
    if (u32Now == u32Rate)
    {
        CamOsPrintf("Set ISP clock:%u SUCCESS!\n", u32Rate);
    }
    else
    {
        CamOsPrintf("Set ISP clock:%u FAIL!Rounded to:%u\n", u32Rate, u32Now);
    }
}

static void _HAL_ISP_DEBUG_IspDbgShow(CamProcSeqFile_t *m, void *pPrivData)
{
    _HAL_ISP_DEBUG_GetOps()->OnDRV_ISP_DbgRead(ISP_DEV_ID, m);
}

static void _HAL_ISP_DEBUG_IspDbgWrite(char *pBuf, int nLen, void *pPrivData)
{
    char szLine[ISP_LINE_LEN];

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    _HAL_ISP_DEBUG_GetOps()->OnDRV_ISP_DbgStore(szLine);
}

static void _HAL_ISP_DEBUG_PrintMloadEntry(MI_U32 u32Id, const u16 *pu16Data, int s32Ret)
{
    if (s32Ret)
    {
        CamOsPrintf("read fail\n");
        return;
    }
    CamOsPrintf("[mload_id:%d] %x %x %x\n", u32Id, pu16Data[0], pu16Data[1], pu16Data[2]);
}

static void _HAL_ISP_DEBUG_ReadMload(ISP_Device_t *pstDev, ISP_ChnData_t *pstChn, MI_U32 u32Table, MI_U32 u32First, MI_U32 u32Num)
{
    MI_ISP_ProcfsOps_t *pstOps = _HAL_ISP_DEBUG_GetOps();
    u16 au16Data[3]            = {0};
    MI_U32 i;

    for (i = u32First; i < u32First + u32Num; i++)
    {
        _HAL_ISP_DEBUG_PrintMloadEntry(i, au16Data,
                                       pstChn ? pstOps->OnHAL_ISP_MloadReadFromDram(pstChn, u32Table, i, au16Data)
                                              : pstOps->OnHAL_ISP_MloadRead(pstDev->halHnd, u32Table, i, au16Data));
    }
}

static MI_U32 _HAL_ISP_DEBUG_GetMloadNum(MI_U32 u32Table)
{
    const ISP_MloadTableItemInfo_t *pstInfo = _HAL_ISP_DEBUG_GetOps()->OnHAL_ISP_MloadGetTableItemInfo(u32Table);

    return pstInfo && pstInfo->bitWidth ? pstInfo->realSizeMem / pstInfo->bitWidth : 0;
}

static void _HAL_ISP_DEBUG_ReadTable(ISP_Device_t *pstDev, ISP_ChnData_t *pstChn, char **apcArg)
{
    MI_U32 u32TableNum = _HAL_ISP_DEBUG_GetOps()->OnHAL_ISP_MloadGetShadIdMax();
    MI_U32 u32Table;
    MI_U32 u32First;
    MI_U32 u32Max;
    MI_S32 s32Num;

    if (!MI_DEBUG_ParseNum(apcArg[0], U32_MAX, &u32Table) || u32Table >= u32TableNum)
    {
        CamOsPrintf("table id:%s is invalid\n", apcArg[0]);
        return;
    }
    u32Max = _HAL_ISP_DEBUG_GetMloadNum(u32Table);
    if (!u32Max)
    {
        CamOsPrintf("invalid table\n");
        return;
    }
    if (!MI_DEBUG_ParseNum(apcArg[1], U32_MAX, &u32First) || u32First >= u32Max)
    {
        CamOsPrintf("%s offset:%s is invalid, range:[0,%d)\n", pstChn ? "dram" : "sram", apcArg[1], u32Max);
        return;
    }
    if (!MI_DEBUG_ParseInt(apcArg[2], -1, S32_MAX, &s32Num))
    {
        return;
    }
    if (s32Num < 0 || s32Num > u32Max - u32First)
    {
        s32Num = u32Max - u32First;
    }
    _HAL_ISP_DEBUG_ReadMload(pstDev, pstChn, u32Table, u32First, s32Num);
}

static void _HAL_ISP_DEBUG_ReadSram(ISP_Device_t *pstDev, char **apcArg)
{
    _HAL_ISP_DEBUG_ReadTable(pstDev, NULL, &apcArg[2]);
}

static void _HAL_ISP_DEBUG_ReadDram(ISP_Device_t *pstDev, char **apcArg)
{
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum(apcArg[2], ISP_CHN_NUM - 1, &u32Chn) || !pstDev->pChnData[u32Chn] || !pstDev->pChnData[u32Chn]->enable)
    {
        CamOsPrintf("chn:%s not support\n", apcArg[2]);
        return;
    }
    _HAL_ISP_DEBUG_ReadTable(pstDev, pstDev->pChnData[u32Chn], &apcArg[3]);
}

static void _HAL_ISP_DEBUG_WritePattern(ISP_Device_t *pstDev, char **apcArg)
{
    static const u16 au16Pattern[] = {0, 0x55aa, 0xaa55, 0x1, 0x0};
    MI_ISP_ProcfsOps_t *pstOps     = _HAL_ISP_DEBUG_GetOps();
    ISP_LocalBufInfo_t stBuf       = {.cache = FALSE};
    ISP_MloadMemCfg_t stCfg        = {.dirty = U32_MAX};
    char szName[]                  = "mload_test";
    MI_U32 u32TableNum             = pstOps->OnHAL_ISP_MloadGetShadIdMax();
    MI_U32 u32Pattern;
    MI_U32 i;

    if (!MI_DEBUG_ParseNum(apcArg[2], ARRAY_SIZE(au16Pattern) - 1, &u32Pattern))
    {
        return;
    }
    stBuf.size = pstOps->OnHAL_ISP_MloadMemLayoutSize(pstDev->halHnd);
    if (pstOps->OnDRV_ISP_AllocLocalBuffer(ISP_DEV_ID, &pstDev->memAlloc, szName, &stBuf))
    {
        CamOsPrintf("alloc mem fail\n");
        return;
    }
    CamOsPrintf("buf size:0x%x, miu addr:0x%llx\n", stBuf.size, (MI_U64)stBuf.miuAddr);
    stCfg.length   = stBuf.size;
    stCfg.virtAddr = stBuf.virtAddr;
    stCfg.miuAddr  = stBuf.miuAddr;
    for (i = 0; i < stBuf.size / sizeof(u16); i++)
    {
        ((u16 *)stBuf.virtAddr)[i] = au16Pattern[u32Pattern];
    }
    if (pstOps->OnHAL_ISP_MloadApply(pstDev->halHnd, &stCfg, 0, u32TableNum, -1))
    {
        CamOsPrintf("apply fail\n");
    }
    for (i = 0; i < u32TableNum; i++)
    {
        if (_HAL_ISP_DEBUG_GetMloadNum(i))
        {
            CamOsPrintf("table:%d\n", i);
            _HAL_ISP_DEBUG_ReadMload(pstDev, NULL, i, 0, _HAL_ISP_DEBUG_GetMloadNum(i));
        }
    }
    pstOps->OnDRV_ISP_FreeLocalBuffer(ISP_DEV_ID, &pstDev->memAlloc, &stBuf);
}

static void _HAL_ISP_DEBUG_IspMloadShow(CamProcSeqFile_t *m, void *pPrivData)
{
    CamProcSeqPrintf(m, "1.write all:\n echo pattern [dev] [pattern]\n pattern: 1-0x55aa,2-0xaa55,3-0x1,4-0x0\n");
    CamProcSeqPrintf(m, "2.read:\n echo read [dev] [tableId] [offset] [count]\n count: -1 for all\n");
    CamProcSeqPrintf(m, "3.read the copy in dram:\n echo dram [dev] [chn] [tableId] [offset] [count]\n");
}

static void _HAL_ISP_DEBUG_IspMloadWrite(char *pBuf, int nLen, void *pPrivData)
{
    static const struct
    {
        const char *szName;
        MI_U32 u32Argc;
        void (*pfnRun)(ISP_Device_t *pstDev, char **apcArg);
    } astCmd[] = {
        {"pattern", 3, _HAL_ISP_DEBUG_WritePattern},
        {"read", 5, _HAL_ISP_DEBUG_ReadSram},
        {"dram", 6, _HAL_ISP_DEBUG_ReadDram},
    };
    ISP_Device_t *pstDev = *(*g_pstIspModDbgParam)->pIspDev;
    char *apcArg[ISP_MAX_ARGS];
    char szLine[ISP_LINE_LEN];
    MI_U32 u32Argc;
    MI_U32 u32Dev;
    MI_U32 i;

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    u32Argc = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    for (i = 0; i < ARRAY_SIZE(astCmd); i++)
    {
        if (u32Argc == astCmd[i].u32Argc && !strcmp(apcArg[0], astCmd[i].szName))
        {
            break;
        }
    }
    if (i == ARRAY_SIZE(astCmd))
    {
        CamOsPrintf("Unknown:%s\n", u32Argc ? apcArg[0] : "");
        return;
    }
    if (!MI_DEBUG_ParseNum(apcArg[1], ISP_DEV_ID, &u32Dev))
    {
        CamOsPrintf("dev:%s not support\n", apcArg[1]);
        return;
    }
    if (!pstDev || !pstDev->halHnd)
    {
        CamOsPrintf("the ISP is not open\n");
        return;
    }
    CamOsMutexLock(&pstDev->devLock);
    astCmd[i].pfnRun(pstDev, apcArg);
    CamOsMutexUnlock(&pstDev->devLock);
}

static const MI_DEBUG_ProcFile_t g_astIspFile[] = {
    {"isp_ints", _HAL_ISP_DEBUG_IspIntsShow, NULL},
    {"isp_info", _HAL_ISP_DEBUG_NothingShow, NULL},
    {"isp_clk", _HAL_ISP_DEBUG_IspClkShow, _HAL_ISP_DEBUG_IspClkWrite},
    {"isp_reset", _HAL_ISP_DEBUG_NothingShow, _HAL_ISP_DEBUG_NothingWrite},
    {"isp_dbg", _HAL_ISP_DEBUG_IspDbgShow, _HAL_ISP_DEBUG_IspDbgWrite},
    {"isp_mload", _HAL_ISP_DEBUG_IspMloadShow, _HAL_ISP_DEBUG_IspMloadWrite},
};

static MI_DEBUG_ProcDir_t g_stIspDir = MI_DEBUG_PROC_DIR(g_astIspFile);

void HalIspProcInit(void)
{
    if (!g_pstIspModDbgParam || !*g_pstIspModDbgParam || g_stIspDir.pstDir)
    {
        return;
    }
    MI_DEBUG_CreateFiles(&g_stIspDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_ISP));
}

void HalIspProcDeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stIspDir);
}
