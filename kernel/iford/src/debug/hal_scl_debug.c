#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "scl_init.h"
#include "mi_scl_datatype.h"
#include "../scl/hal_common/mhal_vpe.h"
#include "scl/mi_scl_internal_datatype.h"
#include "../scl/hal_common/iford/hal_scl_platform.h"
#include "../scl/hal_common/iford/hal_scl_utility.h"
#include "../scl/mi_scl_impl_datatype.h"
#include "debug/mi_scl_debug.h"
#include "internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

#define RIU_BANK_ALL 0xffffffff
#define FILTER_TBL_SIZE 0x140
#define BANK_PRINT_SIZE 0x400
#define BANK_PRINT(pBuf, ...) \
    CamOsSnprintf((pBuf) + CamOsStrlen(pBuf), BANK_PRINT_SIZE - 1 - CamOsStrlen(pBuf), __VA_ARGS__)

extern MI_SCL_IMPL_ModDbgParams_t **g_pstSclModDbgParam;

struct HAL_SCL_DEBUG_ModuleParam_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_U32 u32initHalSclDeBugCnt;
    HAL_SCL_COMMON_InModeType_e eInMode;
    CamProcEntry_t *pHalSclDeBugEntry;
    char *pMatrixBankPrint;
};

typedef struct HAL_SCL_DEBUG_ModuleParam_s HAL_SCL_DEBUG_ModuleParam_t;

MI_S32 MI_SCL_DEBUG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg);
MI_S32 MI_SCL_DEBUG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstClkDescript);

static void _HAL_SCL_SYSFS_PrintChnProc(CamProcSeqFile_t *m, MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);

static HAL_SCL_DEBUG_ModuleParam_t g_stHalDbgModParam = {.DevId = 2, .ChnId = 6, .eInMode = E_HAL_SCL_COMMON_INMODE_RDMA};

static MI_U32 _riu_read(MI_U32 n, ...)
{
    MI_U32  u32Offset;
    MI_U32  u32Mask;
    MI_U32  u32Ret = 0;
    MI_U32  i;
    MI_U32  u32Reg = 0x3f400000 + n * 0x80;
    MI_BOOL bOneReg;
    char *  pBuf;
    va_list args;

    va_start(args, n);
    u32Offset = va_arg(args, MI_U32);
    if (u32Offset == 0xffffffff)
    {
        u32Offset = 0;
        u32Mask   = 0xffff;
        bOneReg   = FALSE;
    }
    else
    {
        u32Mask = va_arg(args, MI_U32);
        if (u32Mask == 0xffffffff)
        {
            u32Mask = 0xffff;
        }
        bOneReg = TRUE;
    }
    va_end(args);
    if (!g_stHalDbgModParam.pMatrixBankPrint)
    {
        g_stHalDbgModParam.pMatrixBankPrint = CamOsMemAlloc(BANK_PRINT_SIZE);
    }
    CamOsMemset(g_stHalDbgModParam.pMatrixBankPrint, 0, BANK_PRINT_SIZE);
    pBuf = g_stHalDbgModParam.pMatrixBankPrint;
    if (!bOneReg)
    {
        BANK_PRINT(pBuf, "BANK:0x%04x\n", n);
        for (i = 0; i < 0x80; i++)
        {
            if ((i & 7) == 0)
            {
                BANK_PRINT(pBuf, "%02x: ", i);
            }
            BANK_PRINT(pBuf, "0x%04x ", *(volatile MI_U16 *)((u32Reg + i) * 4));
            if ((i & 7) == 7)
            {
                BANK_PRINT(pBuf, "\n");
            }
        }
    }
    else
    {
        BANK_PRINT(pBuf, "BANK:0x%04x 16bit-offset 0x%02x Mask: 0x%04x\n", n, u32Offset, u32Mask);
        u32Ret = *(volatile MI_U16 *)((u32Reg + u32Offset) * 4) & u32Mask;
        BANK_PRINT(pBuf, "0x%04x\n", u32Ret);
    }
    CamOsPrintf("%s", pBuf);
    return u32Ret;
}

static void _HAL_SCL_DEBUG_DumpOutBankInfo(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_HWSclId_e eSclId, MI_BOOL bhasRealtime)
{
    MI_U32 u32Idx;

    switch (eSclId)
    {
        case E_MI_SCL_HWSCL0:
            u32Idx = 0;
            break;
        case E_MI_SCL_HWSCL1:
            u32Idx = 1;
            break;
        case E_MI_SCL_HWSCL2:
            u32Idx = 2;
            break;
        default:
            return;
    }
    _riu_read(0x1227 + u32Idx, RIU_BANK_ALL);
    if (pstDevRes->u32BindMringH26x)
    {
        _riu_read(0x1253 + u32Idx, RIU_BANK_ALL);
    }
    if (bhasRealtime)
    {
        _riu_read(0x1215 + u32Idx, RIU_BANK_ALL);
    }
}

static void _HAL_SCL_DEBUG_DumpSrcBankInfo(MI_SCL_IMPL_SourceSelect_e eSrcId)
{
    if (eSrcId == E_MI_SCL_SRC_FROM_RDMA0)
    {
        _riu_read(0x1212, RIU_BANK_ALL);
        _riu_read(0x1251, RIU_BANK_ALL);
    }
    else if (eSrcId == E_MI_SCL_SRC_FROM_RDMA1)
    {
        _riu_read(0x1213, RIU_BANK_ALL);
        _riu_read(0x125c, RIU_BANK_ALL);
    }
}

void HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SCL_IMPL_SourceSelect_e eSrcId;
    MI_BOOL                    bhasRealtime = FALSE;
    MI_U32                     i;

    _riu_read(0x1210, RIU_BANK_ALL);
    _riu_read(0x1211, RIU_BANK_ALL);
    for (eSrcId = E_MI_SCL_SRC_FROM_INVALID; eSrcId < E_MI_SCL_SRC_FROM_MAX; eSrcId++)
    {
        if (!(pstDevRes->u32SclSrcMask & (1 << eSrcId)))
        {
            continue;
        }
        switch (eSrcId)
        {
            case E_MI_SCL_SRC_FROM_ISP_REALTIME:
            case E_MI_SCL_SRC_FROM_YUV_REALTIME:
            case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
            case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
            case E_MI_SCL_SRC_FROM_HVP_REALTIME0:
                bhasRealtime = TRUE;
                break;
            default:
                break;
        }
        _HAL_SCL_DEBUG_DumpSrcBankInfo(eSrcId);
    }
    for (i = 0; i < 3; i++)
    {
        if (pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask & (1 << i))
        {
            _HAL_SCL_DEBUG_DumpOutBankInfo(pstDevRes, 1 << i, bhasRealtime);
        }
    }
}

static void _HAL_SCL_DEBUG_IntsStore(char *u8Buf, int nLen, void *v)
{
    char pu8SafeBuf[64]   = {0};
    char pu8InModeKey[64] = {0};

    if (nLen > (int)sizeof(pu8SafeBuf) - 1)
    {
        nLen = sizeof(pu8SafeBuf) - 1;
    }
    CamOsMemcpy(pu8SafeBuf, u8Buf, nLen);
    pu8SafeBuf[nLen] = 0;
    if (CamOsSscanf(pu8SafeBuf, "%s", pu8InModeKey) != 1)
    {
        DBG_ERR(1170, "%s is not in hex or decimal form.\n", pu8SafeBuf);
        return;
    }
    if (CamOsStrncmp(pu8InModeKey, "isp", CamOsStrlen("isp")) == 0)
    {
        g_stHalDbgModParam.eInMode = E_HAL_SCL_COMMON_INMODE_ISP;
    }
    else if (CamOsStrncmp(pu8InModeKey, "vif", CamOsStrlen("vif")) == 0)
    {
        g_stHalDbgModParam.eInMode = E_HAL_SCL_COMMON_INMODE_VIF;
    }
    else if (CamOsStrncmp(pu8InModeKey, "rdma0", CamOsStrlen("rdma0")) == 0)
    {
        g_stHalDbgModParam.eInMode = E_HAL_SCL_COMMON_INMODE_RDMA;
    }
    else if (CamOsStrncmp(pu8InModeKey, "rdma1", CamOsStrlen("rdma1")) == 0)
    {
        g_stHalDbgModParam.eInMode = E_HAL_SCL_COMMON_INMODE_RDMA1;
    }
    else
    {
        DBG_ERR(1177, "%s eInMode Parameter error.\n", pu8SafeBuf);
    }
}

static void _HAL_SCL_DEBUG_HvspShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "echo [Id] [up/down] [file_path_v] [file_path_h]\n");
}

static MI_SCL_IMPL_ProcfsOps_t *HAL_SCL_DEBUG_GetProcfsOps(void)
{
    MI_SCL_IMPL_ProcfsOps_t *pVal;

    if (((g_pstSclModDbgParam == (MI_SCL_IMPL_ModDbgParams_t **)0) || (*g_pstSclModDbgParam == (MI_SCL_IMPL_ModDbgParams_t *)0)) || (pVal = (*g_pstSclModDbgParam)->pstSclProcfsOps, pVal == (MI_SCL_IMPL_ProcfsOps_t *)0))
    {
        DBG_ERR(496, "proc ops is NULL\n");
        pVal = (MI_SCL_IMPL_ProcfsOps_t *)0;
    }
    return pVal;
}

void _HAL_SCL_DEBUG_SplitString(MI_U8 *pStr, HAL_SCL_DEBUG_StringCfg_t *pstStrCfg, MI_U32 u32TblSize)
{
    char   szDelim[2] = " ";
    char * pCur       = (char *)pStr;
    MI_U32 u32Cnt     = 0;

    while (pCur && CamOsStrlen(pCur) != 0 && u32Cnt != u32TblSize)
    {
        pstStrCfg->argv[u32Cnt] = (MI_U8 *)CamOsStrsep(&pCur, szDelim);
        u32Cnt++;
    }
    pstStrCfg->argc = u32Cnt;
}

static CamFsRet_e _HAL_SCL_DEBUG_OpenFile(MI_U8 *pu8Path, CamFsFd *pfp)
{
    CamFsRet_e eRet = CamFsOpen(pfp, (char *)pu8Path, CAM_FS_O_RDONLY, 0);

    if (eRet != CAM_FS_OK)
    {
        DBG_ERR(528, "Fail : %s\n", pu8Path);
    }
    return eRet;
}

static CamFsRet_e _HAL_SCL_DEBUG_CloseFile(CamFsFd fp)
{
    CamFsRet_e eRet = CamFsClose(fp);

    if (eRet != CAM_FS_OK)
    {
        DBG_ERR(539, "FsClose Fail\n");
    }
    return eRet;
}

static CamFsRet_e _HAL_SCL_DEBUG_ReadFile(CamFsFd fp, MI_U8 *buf, MI_U32 u32ReadLen)
{
    MI_U32 u32RetLen = CamFsRead(fp, buf, u32ReadLen);

    if (u32RetLen != u32ReadLen)
    {
        DBG_ERR(551, "Fail : readlen=0x%x, retLen=0x%x\n", u32ReadLen, u32RetLen);
        return CAM_FS_FAIL;
    }
    return CAM_FS_OK;
}

static MI_U32 _HAL_SCL_DEBUG_GetSize(CamFsFd fp)
{
    int nStart = CamFsSeek(fp, 0, CAM_FS_SEEK_CUR);
    int nEnd   = CamFsSeek(fp, 0, CAM_FS_SEEK_END);

    CamFsSeek(fp, 0, CAM_FS_SEEK_SET);
    return nEnd - nStart;
}

static void _MI_SCL_DEBUG_StringTransFilterTblVal(HAL_SCL_DEBUG_StringCfg_t *pstStrCfg, MI_U8 **ppu8FilterTbl)
{
    int i;

    for (i = 0; i < FILTER_TBL_SIZE; i++)
    {
        if (CamOsStrncmp((char *)pstStrCfg->argv[i], "", 2) == 0)
        {
            DBG_WRN(579, "NULL pointer at [%d]\n", i);
            continue;
        }
        (*ppu8FilterTbl)[i] = CamOsStrtol((char *)pstStrCfg->argv[i], NULL, 16);
    }
}

static void _HAL_SCL_DEBUG_ContiguousMemReleaseUnmap(MI_U32 u32Len, MI_PHY *phyAddr, MI_U8 **ppu8Addr)
{
    if (*ppu8Addr)
    {
        CamOsMemUnmap(*ppu8Addr, u32Len);
        *ppu8Addr = NULL;
    }
    if (*phyAddr)
    {
        CamOsContiguousMemRelease(*phyAddr);
        *phyAddr = 0;
    }
}

static MI_U32 _HAL_SCL_DEBUG_ContiguousMemAllocMmap(MI_U32 u32Len, MI_PHY *phyAddr, MI_U8 **ppu8Addr)
{
    MI_U32 u32Ret;

    *phyAddr = CamOsContiguousMemAlloc(u32Len);
    if (!*phyAddr)
    {
        *ppu8Addr = NULL;
        u32Ret    = MI_ERR_SCL_NOMEM;
        goto fail;
    }
    *ppu8Addr = CamOsMemMap(*phyAddr, u32Len, FALSE);
    if (!*ppu8Addr)
    {
        u32Ret = MI_ERR_SCL_NOBUF;
        goto fail;
    }
    return MI_SUCCESS;

fail:
    _HAL_SCL_DEBUG_ContiguousMemReleaseUnmap(u32Len, phyAddr, ppu8Addr);
    return u32Ret;
}

static MI_U32 _HAL_SCL_DEBUG_TransFileFilterTbl(MI_U8 *pu8FileName, MI_U8 **ppu8FilterTbl)
{
    MI_U32                    u32ReadLen, u32Ret;
    CamFsFd                   stReadFile;
    MI_U8 *                   pu8FileBuf = NULL;
    MI_PHY                    phyAddr    = 0;
    HAL_SCL_DEBUG_StringCfg_t stStrCfg;

    if (_HAL_SCL_DEBUG_OpenFile(pu8FileName, &stReadFile) != CAM_FS_OK)
    {
        DBG_ERR(640, "open file fail \n");
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    CamOsMemset(&stStrCfg, 0, sizeof(stStrCfg));
    stStrCfg.argv = CamOsMemAlloc(FILTER_TBL_SIZE * sizeof(MI_U8 *));
    if (!stStrCfg.argv)
    {
        DBG_ERR(649, "Alloc fail \n");
        u32Ret = MI_ERR_SCL_NOMEM;
        goto close;
    }
    u32ReadLen = _HAL_SCL_DEBUG_GetSize(stReadFile);
    u32Ret     = _HAL_SCL_DEBUG_ContiguousMemAllocMmap(u32ReadLen + 1, &phyAddr, &pu8FileBuf);
    if (u32Ret != MI_SUCCESS)
    {
        DBG_ERR(659, "AllocMmap fail %d\n", u32Ret);
        goto release;
    }
    if (_HAL_SCL_DEBUG_ReadFile(stReadFile, pu8FileBuf, u32ReadLen) != CAM_FS_OK)
    {
        DBG_ERR(665, "ReadFile fail \n");
        u32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto unmap;
    }
    pu8FileBuf[u32ReadLen] = 0;
    _HAL_SCL_DEBUG_SplitString(pu8FileBuf, &stStrCfg, FILTER_TBL_SIZE);
    if (stStrCfg.argc < FILTER_TBL_SIZE)
    {
        DBG_WRN(675, "strCnt %u less than need table size %u \n", stStrCfg.argc, FILTER_TBL_SIZE);
    }
    _MI_SCL_DEBUG_StringTransFilterTblVal(&stStrCfg, ppu8FilterTbl);

unmap:
    _HAL_SCL_DEBUG_ContiguousMemReleaseUnmap(u32ReadLen + 1, &phyAddr, &pu8FileBuf);
release:
    CamOsMemRelease(stStrCfg.argv);
close:
    _HAL_SCL_DEBUG_CloseFile(stReadFile);
    return u32Ret;
}

static void _HAL_SCL_DEBUG_HvspStore(char *u8Buf, int nLen, void *v)
{
    MI_U32  u32HvspId            = 0;
    MI_U8 * pu8FilterTblV        = NULL;
    MI_U8 * pu8FilterTblH        = NULL;
    char    pu8UpKey[64]         = {0};
    char    pu8HsptablePath[128] = {0};
    char    pu8VsptablePath[128] = {0};
    char    pu8SafeBuf[320]      = {0};
    MI_BOOL bUp;
    MI_U32  u32RetH, u32RetV;

    if (nLen > (int)sizeof(pu8SafeBuf) - 1)
    {
        nLen = sizeof(pu8SafeBuf) - 1;
    }
    CamOsMemcpy(pu8SafeBuf, u8Buf, nLen);
    pu8SafeBuf[nLen] = 0;
    if (CamOsSscanf(pu8SafeBuf, "%d %s %s %s", &u32HvspId, pu8UpKey, pu8VsptablePath, pu8HsptablePath) != 4)
    {
        DBG_ERR(1093, "%s is not in decimal or string form.\n", pu8SafeBuf);
        goto exit;
    }
    if (u32HvspId >= 3)
    {
        DBG_ERR(1099, "Port [%d] can't larger than [%d + ]!\n", u32HvspId, 3);
        goto exit;
    }
    bUp = CamOsStrncmp(pu8UpKey, "up", CamOsStrlen("up")) == 0;
    if (CamOsStrncmp(pu8VsptablePath, "NULL", CamOsStrlen("NULL")) == 0 || CamOsStrncmp(pu8HsptablePath, "NULL", CamOsStrlen("NULL")) == 0)
    {
        MI_SCL_DEBUG_ReleaseFilterTbl(u32HvspId, TRUE);
        MI_SCL_DEBUG_ReleaseFilterTbl(u32HvspId, FALSE);
        goto exit;
    }
    pu8FilterTblV = CamOsMemAlloc(FILTER_TBL_SIZE);
    pu8FilterTblH = CamOsMemAlloc(FILTER_TBL_SIZE);
    if (!pu8FilterTblV || !pu8FilterTblH)
    {
        DBG_ERR(1123, "alloc fail\n");
        goto exit;
    }
    u32RetH = _HAL_SCL_DEBUG_TransFileFilterTbl((MI_U8 *)pu8HsptablePath, &pu8FilterTblH);
    u32RetV = _HAL_SCL_DEBUG_TransFileFilterTbl((MI_U8 *)pu8VsptablePath, &pu8FilterTblV);
    if (u32RetH == MI_SUCCESS && u32RetV == MI_SUCCESS)
    {
        MI_SCL_DEBUG_LoadHvspFilterTbl(u32HvspId, bUp, FILTER_TBL_SIZE, pu8FilterTblH, pu8FilterTblV);
    }

exit:
    if (pu8FilterTblV)
    {
        CamOsMemRelease(pu8FilterTblV);
    }
    if (pu8FilterTblH)
    {
        CamOsMemRelease(pu8FilterTblH);
    }
}

static void _HAL_SCL_DEBUG_FuncStore(char *u8Buf, int nLen, void *v)
{
    s32 s32Ret;
    u32 u32Val;
    MI_SCL_IMPL_FuncType_e eFuncType;
    u32 u32Val2 = 0;
    char cVals[64] = {0};
    char cVals2[64] = {0};

    if (nLen > 0x3e)
    {
        nLen = 0x3f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%s %d", cVals2, &u32Val2);
    if (s32Ret == 2)
    {
        u32Val = CamOsStrlen("reset");
        s32Ret = CamOsStrncmp(cVals2, "reset", u32Val);
        eFuncType = E_MI_SCL_IMPL_FUNC_RESET;
        if (s32Ret != 0)
        {
            u32Val = CamOsStrlen("jpe2sc");
            s32Ret = CamOsStrncmp(cVals2, "jpe2sc", u32Val);
            if (s32Ret == 0)
            {
                eFuncType = E_MI_SCL_IMPL_FUNC_JPE2SC_RDY;
            }
            else
            {
                u32Val = CamOsStrlen("ven2sc");
                s32Ret = CamOsStrncmp(cVals2, "ven2sc", u32Val);
                if (s32Ret == 0)
                {
                    eFuncType = E_MI_SCL_IMPL_FUNC_VEN2SC_RDY;
                }
                else
                {
                    u32Val = CamOsStrlen("ddaen");
                    s32Ret = CamOsStrncmp(cVals2, "ddaen", u32Val);
                    if (s32Ret == 0)
                    {
                        eFuncType = E_MI_SCL_IMPL_FUNC_DDA_EN;
                    }
                    else
                    {
                        u32Val = CamOsStrlen("ddahthmult");
                        s32Ret = CamOsStrncmp(cVals2, "ddahthmult", u32Val);
                        if (s32Ret == 0)
                        {
                            eFuncType = E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT;
                        }
                        else
                        {
                            u32Val = CamOsStrlen("ddahthdiv");
                            s32Ret = CamOsStrncmp(cVals2, "ddahthdiv", u32Val);
                            if (s32Ret == 0)
                            {
                                eFuncType = E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV;
                            }
                            else
                            {
                                u32Val = CamOsStrlen("ddavthmult");
                                s32Ret = CamOsStrncmp(cVals2, "ddavthmult", u32Val);
                                if (s32Ret == 0)
                                {
                                    eFuncType = E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT;
                                }
                                else
                                {
                                    u32Val = CamOsStrlen("ddavthdiv");
                                    s32Ret = CamOsStrncmp(cVals2, "ddavthdiv", u32Val);
                                    if (s32Ret != 0)
                                    {
                                        DBG_ERR(874, "%s is not support Function type %d \n", cVals, 8);
                                        return;
                                    }
                                    eFuncType = E_MI_SCL_IMPL_FUNC_DDA_VTH_DIV;
                                }
                            }
                        }
                    }
                }
            }
        }
        MI_SCL_DEBUG_SetFuncVal(eFuncType, (MI_U8)u32Val2);
    }
    else
    {
        DBG_ERR(867, "%s is not in hex or decimal form.\n", cVals);
    }
}

static __always_inline const char *_HAL_SCL_DEBUG_FuncTypeToString(MI_SCL_IMPL_FuncType_e eFuncType)
{
    switch (eFuncType)
    {
        case E_MI_SCL_IMPL_FUNC_RESET:
            return "reset";
        case E_MI_SCL_IMPL_FUNC_JPE2SC_RDY:
            return "jpe2sc";
        case E_MI_SCL_IMPL_FUNC_VEN2SC_RDY:
            return "ven2sc";
        case E_MI_SCL_IMPL_FUNC_DDA_EN:
            return "ddaen";
        case E_MI_SCL_IMPL_FUNC_DDA_HTH_MULT:
            return "ddahthmult";
        case E_MI_SCL_IMPL_FUNC_DDA_HTH_DIV:
            return "ddahthdiv";
        case E_MI_SCL_IMPL_FUNC_DDA_VTH_MULT:
            return "ddavthmult";
        default:
            return "ddavthdiv";
    }
}

static void _HAL_SCL_DEBUG_FuncShow(CamProcSeqFile_t *m, void *v)
{
    MI_SCL_IMPL_FuncType_e eFuncType;
    MI_U8                  u8Val = 0;

    for (eFuncType = E_MI_SCL_IMPL_FUNC_RESET; eFuncType < E_MI_SCL_IMPL_FUNC_MAX; eFuncType++)
    {
        MI_SCL_DEBUG_GetFuncVal(eFuncType, &u8Val);
        CamProcSeqPrintf(m, "(%13s) [%d]\n", _HAL_SCL_DEBUG_FuncTypeToString(eFuncType), u8Val);
    }
}

static void _HAL_SCL_DEBUG_MessageStore(char *u8Buf, int nLen, void *v)
{
    s32 s32Ret;
    MI_U32 stU32 = 0;
    char cVals[64] = {0};

    if (nLen > 0x3e)
    {
        nLen = 0x3f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%d", &stU32);
    if (s32Ret == 1)
    {
        MI_SCL_DEBUG_SetDbgMsgLv(stU32);
    }
    else
    {
        DBG_ERR(834, "%s is not in hex or decimal form.\n", cVals);
    }
}

static void _HAL_SCL_DEBUG_MessageShow(CamProcSeqFile_t *m, void *v)
{
    MI_U32 stU32 = 0;

    MI_SCL_DEBUG_GetDbgMsgLv(&stU32);
    CamProcSeqPrintf(m, "u32DbgMsgLv [%d]\n", stU32);
}

static void _HAL_SCL_DEBUG_LimitRangeEnStore(char *u8Buf, int nLen, void *v)
{
    s32 s32Ret;
    u32 u32Val = 0;
    char cVals[64] = {0};

    if (nLen > 0x3e)
    {
        nLen = 0x3f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%u", &u32Val);
    if (s32Ret == 1)
    {
        MI_SCL_DEBUG_SetLimitRange((MI_BOOL)u32Val);
    }
    else
    {
        DBG_ERR(805, "%s is not in hex or decimal form.\n", cVals);
    }
}

static void _HAL_SCL_DEBUG_LimitRangeEnShow(CamProcSeqFile_t *m, void *v)
{
    MI_BOOL bEn = FALSE;

    MI_SCL_DEBUG_GetLimitRange(&bEn);
    CamProcSeqPrintf(m, "LimitRangeEn [%d]\n", bEn);
}

static void _HAL_SCL_DEBUG_InsertionSort(MI_U32 *pu32SortData, MI_U32 u32DataSize)
{
    MI_U32 i;
    MI_U32 k;
    MI_S32 j;

    for (i = 1; i < u32DataSize; i++)
    {
        k = i;
        for (j = i - 1; j >= 0; j--)
        {
            if (pu32SortData[k] < pu32SortData[j])
            {
                pu32SortData[k] ^= pu32SortData[j];
                pu32SortData[j] ^= pu32SortData[k];
                pu32SortData[k] ^= pu32SortData[j];
                k = j;
            }
        }
    }
}

static void _HAL_SCL_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v)
{
    MI_SCL_IMPL_ClkDescript_t *pstClkDescript = NULL;
    MI_U32                     au32SortClkRateHz[8];
    MI_U32                     u32CurIdx = 0;
    MI_U32                     i;

    MI_SCL_DEBUG_GetClkDescript(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &pstClkDescript);
    if (!pstClkDescript)
    {
        DBG_ERR(759, "GetClkDescript fail\n");
        return;
    }
    CamOsMemcpy(au32SortClkRateHz, pstClkDescript->au32ClkRateHz, sizeof(au32SortClkRateHz));
    _HAL_SCL_DEBUG_InsertionSort(au32SortClkRateHz, pstClkDescript->u32MaxClkIdx);
    for (i = 0; i < pstClkDescript->u32MaxClkIdx; i++)
    {
        CamProcSeqPrintf(m, "[%u] %u", i, au32SortClkRateHz[i]);
        if (au32SortClkRateHz[i] == pstClkDescript->stSclClkCfg.u32CurClkRateHz)
        {
            CamProcSeqPrintf(m, " <-------");
        }
        if (au32SortClkRateHz[i] == pstClkDescript->u32CurClkSourceRateHz)
        {
            u32CurIdx = i;
        }
        CamProcSeqPrintf(m, "\n");
    }
    if (pstClkDescript->u32CurClkSourceRateHz != pstClkDescript->stSclClkCfg.u32CurClkRateHz)
    {
        MI_U64 u64ExtClk = (MI_U64)pstClkDescript->u32CurClkSourceRateHz * pstClkDescript->u8ExtClkNumerator / pstClkDescript->u8ExtClkDenominator;

        CamProcSeqPrintf(m, "ExtClock[%u]:\n", pstClkDescript->stSclClkCfg.u32CurClkRateHz);
        CamProcSeqPrintf(m, "[%d] [%u * %u / %u] =  %llu", u32CurIdx, pstClkDescript->u32CurClkSourceRateHz, pstClkDescript->u8ExtClkNumerator,
                         pstClkDescript->u8ExtClkDenominator, u64ExtClk);
        CamProcSeqPrintf(m, " <-------\n");
    }
}

static void _HAL_SCL_DEBUG_ClkStore(char *u8Buf, int nLen, void *v)
{
    MI_U32                     u32ClkRate     = 0;
    MI_SCL_IMPL_ClkDescript_t *pstClkDescript = NULL;
    MI_SCL_IMPL_ClkConfig_t    stSclClkCfg;
    char                       pu8SafeBuf[64] = {0};

    MI_SCL_DEBUG_GetClkDescript(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &pstClkDescript);
    if (!pstClkDescript)
    {
        DBG_ERR(704, "GetClkCfg fail\n");
        return;
    }
    if (nLen > (int)sizeof(pu8SafeBuf) - 1)
    {
        nLen = sizeof(pu8SafeBuf) - 1;
    }
    CamOsMemcpy(pu8SafeBuf, u8Buf, nLen);
    pu8SafeBuf[nLen] = 0;
    if (CamOsSscanf(pu8SafeBuf, "%u", &u32ClkRate) != 1)
    {
        DBG_ERR(713, "%s is not in hex or decimal form or over range.\n", pu8SafeBuf);
        return;
    }
    stSclClkCfg.u32CurClkRateHz = u32ClkRate;
    if (MI_SCL_DEBUG_SetClkCfg(E_MI_SCL_IMPL_CLKTYPE_FCLK1, &stSclClkCfg) != MI_SUCCESS)
    {
        DBG_WRN(721, "set type %d clk %u fail\n", E_MI_SCL_IMPL_CLKTYPE_FCLK1, stSclClkCfg.u32CurClkRateHz);
        return;
    }
    CamOsPrintf("set clk %u\n", u32ClkRate);
}

static void _HAL_SCL_DEBUG_ProcStore(char *u8Buf, int nLen, void *v)
{
    char szBuf[64] = {0};
    u32 u32DevId = 0;
    u32 u32ChnId = 0;
    s32 s32Cnt;

    if (nLen > sizeof(szBuf) - 1)
    {
        nLen = sizeof(szBuf) - 1;
    }
    CamOsMemcpy(szBuf, u8Buf, nLen);
    szBuf[nLen] = 0;
    s32Cnt = CamOsSscanf(szBuf, "%u %u", &u32DevId, &u32ChnId);
    if (s32Cnt == 1)
    {
        g_stHalDbgModParam.DevId = u32DevId;
    }
    else if (s32Cnt == 2)
    {
        g_stHalDbgModParam.DevId = u32DevId;
        g_stHalDbgModParam.ChnId = u32ChnId;
    }
    else
    {
        DBG_ERR(922, "%s is not in hex or decimal form.\n", szBuf);
    }
}

static void _HAL_SCL_DEBUG_ProcShow(CamProcSeqFile_t *m, void *v)
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;

    if (g_stHalDbgModParam.DevId < 2 && g_stHalDbgModParam.ChnId < (*g_pstSclModDbgParam)->pstModuleDbgAttr->u32MaxChnNum + 2)
    {
        _HAL_SCL_SYSFS_PrintChnProc(m, g_stHalDbgModParam.DevId, g_stHalDbgModParam.ChnId);
        return;
    }
    for (DevId = 0; DevId < 2; DevId++)
    {
        for (ChnId = 0; ChnId < 6; ChnId++)
        {
            _HAL_SCL_SYSFS_PrintChnProc(m, DevId, ChnId);
        }
    }
}

static void _HAL_SCL_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v)
{
    static const char *const    apcIrqName[4] = {"Vsync", "Done", "DVsync", "CrcFail"};
    HAL_SCL_COMMON_InModeType_e enHalInMode   = g_stHalDbgModParam.eInMode;
    MI_U16                      u16ProcessCnt = 0;
    MI_SCL_IMPL_IrqStat_t *     pstIraStat    = NULL;
    int                         i;

    MI_SCL_DEBUG_GetIrqStat(enHalInMode, &pstIraStat);
    MI_SCL_DEBUG_GetProcessCnt(enHalInMode, &u16ProcessCnt);
    if (!pstIraStat)
    {
        DBG_ERR(1199, "GetIrqStat fail\n");
        return;
    }
    CamProcSeqPrintf(m, "%-10s[%d]\n", "Mode", enHalInMode);
    CamProcSeqPrintf(m, "%-10s[%u]\n", "Process", u16ProcessCnt);
    for (i = 0; i < 4; i++)
    {
        CamProcSeqPrintf(m, "%-10s[%u]\n", apcIrqName[i], pstIraStat->u16IrqCnt[i]);
    }
    CamProcSeqPrintf(m, "======= Time =======\n");
    CamProcSeqPrintf(m, "%-16s[%llu] us\n", "Process-Process", pstIraStat->u64CurProcDiffProcTime);
    CamProcSeqPrintf(m, "%-16s[%llu] us\n", "Vsync-Done", pstIraStat->u64CurVsyncDiffDoneTime);
    CamProcSeqPrintf(m, "%-16s[%u.%u]\n", "SW FPS", pstIraStat->u16SwFps100x / 100, pstIraStat->u16SwFps100x % 100);
    CamProcSeqPrintf(m, "%-16s[%u.%u]\n", "HW FPS", pstIraStat->u16HwFps100x / 100, pstIraStat->u16HwFps100x % 100);
}

static void _HAL_SCL_SYSFS_PrintChnProc(CamProcSeqFile_t *m, MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_SCL_IMPL_ChnRes_t *pstChn;
    u32 u32OutMode;
    u32 i;

    if (!HAL_SCL_DEBUG_GetProcfsOps() || !HAL_SCL_DEBUG_GetProcfsOps()->OnMI_SCL_CHECK_DevChnCreate)
    {
        return;
    }
    if (HAL_SCL_DEBUG_GetProcfsOps()->OnMI_SCL_CHECK_DevChnCreate(DevId, ChnId) != 0)
    {
        return;
    }
    pstChn = (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[DevId].pstChnRes[ChnId];
    if (!pstChn)
    {
        DBG_ERR(943, "pstChn Is Null\n");
        return;
    }
    pstCmdQInf = (*g_pstSclModDbgParam)->pstSclModRes->stDevRes[pstChn->devId].pstCmdQInf;
    CamProcSeqPrintf(m, "========== [dev %u, chn %u] ==========\n", DevId, ChnId);
    CamProcSeqPrintf(m, "%-6s%-13s%-5s\n", "oMod", "Cmdq", "halM");
    CamProcSeqPrintf(m, "%-5d0x%-12px0x%-4x\n", pstChn->stHalTopRes.eOutMode, pstCmdQInf, pstChn->stHalTopRes.eHalInMode);
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s\n", "Port", "CrpE", "CrpX", "CrpY", "CrpW", "CrpH", "DdaW", "DdaH", "W", "H", "Filt", "BwEn", "BwX", "Mir", "Flip", "Type", "Comp", "Fmt", "EncN", "Crc");
    for (i = 0; i < 11; i++)
    {
        MI_SCL_IMPL_PipeAttr_t *pstAttr = &pstChn->astHalPipeRes[i].stAttr;

        u32OutMode = pstChn->stHalTopRes.eOutMode;
        if (u32OutMode & (1 << i))
        {
            CamProcSeqPrintf(m, "%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d\n", i, pstAttr->bCropEn, pstAttr->stPreCrop.u16X, pstAttr->stPreCrop.u16Y, pstAttr->stPreCrop.u16Width, pstAttr->stPreCrop.u16Height, pstChn->astHalPipeRes[i].stDdaHvspCfg.u16DdaOutW, pstChn->astHalPipeRes[i].stDdaHvspCfg.u16DdaOutH, pstAttr->stSize.u16Width, pstAttr->stSize.u16Height, pstAttr->eMhalFilterType, pstAttr->bByteWriteEn, pstAttr->u16HStart, pstAttr->bMirror, pstAttr->bFlip, pstAttr->eWdmaType, pstAttr->eCompress, pstAttr->eFormat, pstAttr->eEncDevNum, pstAttr->eCrc);
        }
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-5s%-9s%-9s%-9s%-5s%-5s%-5s%-9s%-9s%-9s%-9s%-9s%-9s\n", "Port", "BufE", "Adr0", "Adr1", "Adr2", "Std0", "Std1", "Std2", "Start0", "Start1", "Start2", "End0", "End1", "End2");
    for (i = 0; i < 11; i++)
    {
        if (pstChn->stHalTopRes.eOutMode & (1 << i))
        {
            MHalVpeSclOutputPortBufferConfig_t *pstCfg = &pstChn->pstSclOutBuffConfig->stCfg[i];

            CamProcSeqPrintf(m, "%-5d%-5d%08llx %08llx %08llx %-5d%-5d%-5d%08llx %08llx %08llx %08llx %08llx %08llx \n", i, pstCfg->bEn, pstCfg->stBufferInfo.u64PhyAddr[0], pstCfg->stBufferInfo.u64PhyAddr[1], pstCfg->stBufferInfo.u64PhyAddr[2], pstCfg->stBufferInfo.u32Stride[0], pstCfg->stBufferInfo.u32Stride[1], pstCfg->stBufferInfo.u32Stride[2], pstCfg->stBufferInfo.u64PhyRingStartAddr[0], pstCfg->stBufferInfo.u64PhyRingStartAddr[1], pstCfg->stBufferInfo.u64PhyRingStartAddr[2], pstCfg->stBufferInfo.u64PhyEndAddr[0], pstCfg->stBufferInfo.u64PhyEndAddr[1], pstCfg->stBufferInfo.u64PhyEndAddr[2]);
        }
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-9s%-9s%-9s%-9s%-9s%-9s%-5s%-5s%-5s%-5s\n", "Port", "HdrAdr0", "HdrAdr1", "HdrAdr2", "HSz0", "HSz1", "HSz2", "BufH", "BufS", "FIdx", "CIdx");
    for (i = 0; i < 11; i++)
    {
        if (pstChn->stHalTopRes.eOutMode & (1 << i))
        {
            MHalVpeSclOutputPortBufferConfig_t *pstCfg = &pstChn->pstSclOutBuffConfig->stCfg[i];

            CamProcSeqPrintf(m, "%-5d%08llx %08llx %08llx %08llx %08llx %08llx %-5d%-5d%-5d%-5d\n", i, pstCfg->stBufferInfo.u64HeaderBaseAddr[0], pstCfg->stBufferInfo.u64HeaderBaseAddr[1], pstCfg->stBufferInfo.u64HeaderBaseAddr[2], pstCfg->stBufferInfo.u64HeaderSize[0], pstCfg->stBufferInfo.u64HeaderSize[1], pstCfg->stBufferInfo.u64HeaderSize[2], pstCfg->stBufferInfo.u16RingBufHeight, pstCfg->stBufferInfo.u16RingBufStartLine, pstCfg->stBufferInfo.u16FrameIdx, pstCfg->stBufferInfo.u16ChnIdx);
        }
    }
    CamProcSeqPrintf(m, "\n");
    CamProcSeqPrintf(m, "%-5s%-5s%-5s%-5s%-6s%-6s%-5s%-6s%-6s%-5s%-5s%-6s\n", "Port", "Pln", "JpeL", "VenL", "HFixE", "HFixI", "HBcE", "VFixE", "VFixI", "VBcE", "LbEn", "BypEn");
    for (i = 0; i < 11; i++)
    {
        if (pstChn->stHalTopRes.eOutMode & (1 << i))
        {
            CamProcSeqPrintf(m, "%-5d%-5d%-5d%-5d%-6d%-6d%-5d%-6d%-6d%-5d%-5d%-6d\n", i, pstChn->astHalPipeRes[i].u16Plane, pstChn->astHalPipeRes[i].bJpeUnlock, pstChn->astHalPipeRes[i].bVencUnlock, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspHFixedTblEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.u8HvspHFixedTblId, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspHBicubicEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspVFixedTblEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.u8HvspVFixedTblId, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspVBicubicEn, pstChn->astHalPipeRes[i].stDdaHvspCfg.bLineBufMd, pstChn->astHalPipeRes[i].stDdaHvspCfg.bHvspBypassEn);
        }
    }
}

static void _HAL_SCL_DEBUG_RegStore(char *u8Buf, int nLen, void *v)
{
    HAL_SCL_DEBUG_StringCfg_t stStrCfg;
    char                      u8SafeBuf[64] = {0};
    MI_BOOL                   bClear;
    MI_U16                    u16bank = 0, u16offset = 0, u16Data = 0, u16Mask = 0;
    MI_U8                     u8Dev = 0xff;

    CamOsMemset(&stStrCfg, 0, sizeof(stStrCfg));
    if (nLen > (int)sizeof(u8SafeBuf) - 1)
    {
        nLen = sizeof(u8SafeBuf) - 1;
    }
    CamOsMemcpy(u8SafeBuf, u8Buf, nLen);
    u8SafeBuf[nLen] = 0;
    stStrCfg.argv   = CamOsMemAlloc(16 * sizeof(MI_U8 *));
    MI_BUG_ON(1234, !stStrCfg.argv);
    _HAL_SCL_DEBUG_SplitString((MI_U8 *)u8SafeBuf, &stStrCfg, 16);
    if (stStrCfg.argc == 0)
    {
        goto exit;
    }
    if (CamOsStrncmp((char *)stStrCfg.argv[0], "clear", 5) == 0)
    {
        bClear = TRUE;
        if (stStrCfg.argc > 1)
        {
            u8Dev = CamOsStrtoul((char *)stStrCfg.argv[1], NULL, 0);
        }
    }
    else if (stStrCfg.argc > 4 && CamOsStrncmp((char *)stStrCfg.argv[0], "add", 3) == 0)
    {
        bClear    = FALSE;
        u16bank   = CamOsStrtoul((char *)stStrCfg.argv[1], NULL, 0);
        u16offset = CamOsStrtoul((char *)stStrCfg.argv[2], NULL, 0);
        u16Data   = CamOsStrtoul((char *)stStrCfg.argv[3], NULL, 0);
        u16Mask   = CamOsStrtoul((char *)stStrCfg.argv[4], NULL, 0);
        if (stStrCfg.argc > 5)
        {
            u8Dev = CamOsStrtoul((char *)stStrCfg.argv[5], NULL, 0);
        }
    }
    else
    {
        goto exit;
    }
    if (u8Dev < 2)
    {
        MI_SCL_DEBUG_SetDbgReg(u8Dev, bClear, u16bank, u16offset, u16Data, u16Mask);
    }
    else
    {
        MI_SCL_DEBUG_SetDbgReg(0, bClear, u16bank, u16offset, u16Data, u16Mask);
        MI_SCL_DEBUG_SetDbgReg(1, bClear, u16bank, u16offset, u16Data, u16Mask);
    }

exit:
    CamOsMemRelease(stStrCfg.argv);
}

static void _HAL_SCL_DEBUG_RegShow(CamProcSeqFile_t *m, void *v)
{
}

static void _HAL_SCL_DEBUG_DvDropStore(char *u8Buf, int nLen, void *v)
{
    MI_U32     u32DvDrop      = 0;
    MI_SCL_DEV dev            = 0;
    char       pu8SafeBuf[64] = {0};

    if (nLen > (int)sizeof(pu8SafeBuf) - 1)
    {
        nLen = sizeof(pu8SafeBuf) - 1;
    }
    CamOsMemcpy(pu8SafeBuf, u8Buf, nLen);
    pu8SafeBuf[nLen] = 0;
    if (CamOsSscanf(pu8SafeBuf, "%d %d", &dev, &u32DvDrop) != 2)
    {
        DBG_ERR(1287, "%s is not in hex or decimal form.\n", pu8SafeBuf);
        return;
    }
    if (dev >= 2)
    {
        DBG_ERR(1293, "dev %d not support\n", dev);
        return;
    }
    MI_SCL_DEBUG_SetDoubleVsyncDrop(dev, u32DvDrop);
}

static void _HAL_SCL_DEBUG_DvDropShow(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqFile_t *pCStack_18;
    MI_BOOL bDrop;

    pCStack_18 = m;
    CamProcSeqPrintf(m,"%-10s%-10s\n","dev","DVDrop");
    pCStack_18 = (CamProcSeqFile_t *)((u32)pCStack_18 & 0xffffff);
    MI_SCL_DEBUG_GetDoubleVsyncDrop(0,&bDrop);
    CamProcSeqPrintf(m,"%-10d%-10d\n",0,(u32)pCStack_18 >> 0x18);
    pCStack_18 = (CamProcSeqFile_t *)((u32)pCStack_18 & 0xffffff);
    MI_SCL_DEBUG_GetDoubleVsyncDrop(1,&bDrop);
    CamProcSeqPrintf(m,"%-10d%-10d\n",1,(u32)pCStack_18 >> 0x18);
}

void HAL_SCL_DEBUG_Init(void)
{
    g_stHalDbgModParam.pHalSclDeBugEntry = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_SCL);
    if (g_stHalDbgModParam.u32initHalSclDeBugCnt != 0 || !g_stHalDbgModParam.pHalSclDeBugEntry)
    {
        return;
    }
    g_stHalDbgModParam.u32initHalSclDeBugCnt = 1;
    if (!CamProcCreate("clk", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_ClkShow, _HAL_SCL_DEBUG_ClkStore, NULL))
    {
        goto fail_clk;
    }
    if (!CamProcCreate("limitRangeEn", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_LimitRangeEnShow, _HAL_SCL_DEBUG_LimitRangeEnStore, NULL))
    {
        goto fail_limitRangeEn;
    }
    if (!CamProcCreate("dbgmg", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_MessageShow, _HAL_SCL_DEBUG_MessageStore, NULL))
    {
        goto fail_dbgmg;
    }
    if (!CamProcCreate("func", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_FuncShow, _HAL_SCL_DEBUG_FuncStore, NULL))
    {
        goto fail_func;
    }
    if (!CamProcCreate("proc", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_ProcShow, _HAL_SCL_DEBUG_ProcStore, NULL))
    {
        goto fail_proc;
    }
    if (!CamProcCreate("hvsp", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_HvspShow, _HAL_SCL_DEBUG_HvspStore, NULL))
    {
        goto fail_hvsp;
    }
    if (!CamProcCreate("ints", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_IntsShow, _HAL_SCL_DEBUG_IntsStore, NULL))
    {
        goto fail_ints;
    }
    if (!CamProcCreate("wreg", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_RegShow, _HAL_SCL_DEBUG_RegStore, NULL))
    {
        goto fail_wreg;
    }
    if (!CamProcCreate("dvDrop", g_stHalDbgModParam.pHalSclDeBugEntry, _HAL_SCL_DEBUG_DvDropShow, _HAL_SCL_DEBUG_DvDropStore, NULL))
    {
        goto fail_dvDrop;
    }
    return;

fail_dvDrop:
    CamProcRemoveEntry("dvDrop", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_wreg:
    CamProcRemoveEntry("wreg", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_ints:
    CamProcRemoveEntry("ints", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_hvsp:
    CamProcRemoveEntry("hvsp", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_proc:
    CamProcRemoveEntry("proc", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_func:
    CamProcRemoveEntry("func", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_dbgmg:
    CamProcRemoveEntry("dbgmg", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_limitRangeEn:
    CamProcRemoveEntry("limitRangeEn", g_stHalDbgModParam.pHalSclDeBugEntry);
fail_clk:
    CamProcRemoveEntry("clk", g_stHalDbgModParam.pHalSclDeBugEntry);
}

void HAL_SCL_DEBUG_DeInit(void)
{
    if (g_stHalDbgModParam.u32initHalSclDeBugCnt != 0)
    {
        if (g_stHalDbgModParam.pMatrixBankPrint != NULL)
        {
            CamOsMemRelease(g_stHalDbgModParam.pMatrixBankPrint);
            g_stHalDbgModParam.pMatrixBankPrint = NULL;
        }
        g_stHalDbgModParam.u32initHalSclDeBugCnt = 0;
        CamProcRemoveEntry("clk",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("limitRangeEn",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("dbgmg",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("func",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("proc",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("hvsp",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("ints",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("wreg",g_stHalDbgModParam.pHalSclDeBugEntry);
        CamProcRemoveEntry("dvDrop",g_stHalDbgModParam.pHalSclDeBugEntry);
    }
}
