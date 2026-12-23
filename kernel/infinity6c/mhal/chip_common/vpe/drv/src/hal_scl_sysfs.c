#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/device.h>
#include "cam_sysfs.h"
#include "cam_fs_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "mi_common_datatype.h"
#include "../pub/mhal_vpe_common.h"
#include "../pub/mhal_vpe.h"
#include "../inc/hal_scl_common.h"
#include "../inc/hal_scl_debug.h"
#include "../inc/hal_scl_clk.h"
#include "../inc/hal_scl_ctx.h"
#include "../../hal/infinity6c/inc/hal_scl_irq.h"
#include "cam_os_wrapper.h"
#include "../../hal/infinity6c/inc/hal_scl_chip.h"
#include "../inc/hal_scl_module.h"
#include "../inc/hal_scl_sysfs.h"

#define HAL_SCL_SYSFS_ARGV_SIZE     0x500
#define HAL_SCL_SYSFS_CTX_MAX       50
#define HAL_SCL_SYSFS_HVSP_PORT_MAX 4
#define HAL_SCL_SYSFS_HVSP_TBL_SIZE 0x140

#define HAL_SCL_SYSFS_FUNC_NAME(enType) \
    (((enType) == E_HAL_SCL_COMMON_FUNC_RESET) ? "reset" \
     : ((enType) == E_HAL_SCL_COMMON_FUNC_JPE2SC_RDY) ? "jpe2sc" \
     : ((enType) == E_HAL_SCL_COMMON_FUNC_VEN2SC_RDY) ? "ven2sc" \
     : ((enType) == E_HAL_SCL_COMMON_FUNC_DDA_EN) ? "ddaen" \
     : ((enType) == E_HAL_SCL_COMMON_FUNC_DDA_HTH_MULT) ? "ddahthmult" \
     : ((enType) == E_HAL_SCL_COMMON_FUNC_DDA_HTH_DIV) ? "ddahthdiv" \
     : ((enType) == E_HAL_SCL_COMMON_FUNC_DDA_VTH_MULT) ? "ddavthmult" \
     : "ddavthdiv")

typedef struct
{
    MI_U32 argc;
    MI_U8 **argv;
} HAL_SCL_SYSFS_StringCfg_t;

CamFsRet_e _HAL_SCL_SYSFS_OpenFile(MI_U8 *pu8Path, MI_U32 u32Flag, MI_U32 u32Mode, CamFsFd *pfp);
CamFsRet_e _HAL_SCL_SYSFS_CloseFile(CamFsFd fp);
CamFsRet_e _HAL_SCL_SYSFS_ReadFile(CamFsFd fp, MI_U8 *buf, MI_U32 u32ReadLen);

extern HAL_SCL_IRQ_Stastic_t g_astIrqSt[4];
extern HAL_SCL_CTX_Config_t *g_astCtxTbl;
extern MI_U16 g_u16CtxCnt;
extern MI_BOOL g_bLimitRangeEn;
extern MI_U8 g_au8Func[E_HAL_SCL_COMMON_FUNC_MAX];
extern MI_BOOL g_abForceSram[4];
extern MI_BOOL g_abForceUp[4];

MI_U16 g_u16CurCtxId = 0;
HAL_SCL_COMMON_InModeType_e g_enMode = E_HAL_SCL_COMMON_INMODE_ISP;

static inline MI_U32 _HAL_SCL_SYSFS_Split(MI_U8 **ppArr, MI_U32 u32Max, MI_U8 *pStr, MI_U8 *pDel)
{
    MI_U8 *pCur = pStr;
    MI_U8 *pToken;
    MI_U32 u32Cnt = 0;

    pToken = (MI_U8 *)strsep((char **)&pCur, (char *)pDel);
    while (pToken && u32Cnt < u32Max)
    {
        ppArr[u32Cnt] = pToken;
        u32Cnt++;
        pToken = (MI_U8 *)strsep((char **)&pCur, (char *)pDel);
    }

    return u32Cnt;
}

static void _HAL_SCL_SYSFS_SplitString(MI_U8 *pStr, HAL_SCL_SYSFS_StringCfg_t *pstStrCfg)
{
    MI_U8 au8Del[2] = " ";
    MI_U32 u32Len;

    u32Len = strlen((char *)pStr);
    if (u32Len)
    {
        pStr[u32Len - 1] = '\0';
    }
    pstStrCfg->argc = _HAL_SCL_SYSFS_Split(pstStrCfg->argv, HAL_SCL_SYSFS_ARGV_SIZE / sizeof(MI_U8 *), pStr, au8Del);
}

inline CamFsRet_e _HAL_SCL_SYSFS_OpenFile(MI_U8 *pu8Path, MI_U32 u32Flag, MI_U32 u32Mode, CamFsFd *pfp)
{
    CamFsRet_e bRet = CamFsOpen(pfp, (char *)pu8Path, u32Flag, u32Mode);

    if (bRet != CAM_FS_OK)
    {
        HAL_SCL_ERR("[%s % @d] Fail : %s\n", __FUNCTION__, 125, pu8Path);
    }

    return bRet;
}

inline CamFsRet_e _HAL_SCL_SYSFS_CloseFile(CamFsFd fp)
{
    CamFsRet_e bRet = CamFsClose(fp);

    if (bRet != CAM_FS_OK)
    {
        HAL_SCL_ERR("[%s % @d] Fail\n", __FUNCTION__, 136);
    }

    return bRet;
}

CamFsRet_e _HAL_SCL_SYSFS_ReadFile(CamFsFd fp, MI_U8 *buf, MI_U32 u32ReadLen)
{
    MI_S32 s32RetLen = CamFsRead(fp, buf, u32ReadLen);
    CamFsRet_e bRet = CAM_FS_OK;

    if (s32RetLen != u32ReadLen)
    {
        HAL_SCL_ERR("[%s % @d] Fail : readlen=0x%x, retLen=0x%x\n", __FUNCTION__, 148, u32ReadLen, s32RetLen);
        bRet = CAM_FS_FAIL;
    }

    return bRet;
}

static inline MI_U32 _HAL_SCL_SYSFS_GetSize(CamFsFd fp)
{
    MI_U32 u32Cur;
    MI_U32 u32End;

    u32Cur = CamFsSeek(fp, 0, SEEK_CUR);
    u32End = CamFsSeek(fp, 0, SEEK_END);
    CamFsSeek(fp, 0, SEEK_SET);

    return u32End - u32Cur;
}

static inline void _HAL_SCL_SYSFS_GetHvspSramBuffer(MI_U16 u16Port, MI_BOOL bUp, void **ppvBuf, MI_BOOL bH)
{
    if (u16Port >= HAL_SCL_SYSFS_HVSP_PORT_MAX)
    {
        HAL_SCL_ERR("[%s] Port can't larger than [%d]! [%d]\n", __FUNCTION__, HAL_SCL_SYSFS_HVSP_PORT_MAX, u16Port);
        return;
    }

    HAL_SCL_CHIP_GetHvspSramBuffer(u16Port, ppvBuf, bH);
    g_abForceSram[u16Port] = true;
    g_abForceUp[u16Port] = bUp;
}

static void _HAL_SCL_SYSFS_SetHvspSramBuffer(MI_U16 u16Port, MI_BOOL bUp, MI_U8 *pu8FileName, MI_BOOL bH)
{
    HAL_SCL_SYSFS_StringCfg_t stSramStr;
    CamFsFd stReadFile;
    MI_U32 u32FileSize;
    MI_U8 *pu8FileBuf;
    MI_U32 u32Byte;
    MI_U8 *pu8SramBuf = NULL;
    MI_U32 u32Value;

    if (_HAL_SCL_SYSFS_OpenFile(pu8FileName, O_RDONLY, 0, &stReadFile) != CAM_FS_OK)
    {
        return;
    }

    stSramStr.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
    u32FileSize = _HAL_SCL_SYSFS_GetSize(stReadFile);
    pu8FileBuf = CamOsMemAlloc(u32FileSize + 1);
    if (!stSramStr.argv || !pu8FileBuf || _HAL_SCL_SYSFS_ReadFile(stReadFile, pu8FileBuf, u32FileSize) != CAM_FS_OK)
    {
        _HAL_SCL_SYSFS_CloseFile(stReadFile);
        goto EXIT;
    }
    _HAL_SCL_SYSFS_CloseFile(stReadFile);
    pu8FileBuf[u32FileSize] = '\0';
    _HAL_SCL_SYSFS_SplitString(pu8FileBuf, &stSramStr);
    if (stSramStr.argc < HAL_SCL_SYSFS_HVSP_TBL_SIZE)
    {
        HAL_SCL_ERR("[%s] Only [%d] words in [%s]\n", __FUNCTION__, stSramStr.argc, pu8FileName);
        goto EXIT;
    }

    _HAL_SCL_SYSFS_GetHvspSramBuffer(u16Port, bUp, (void **)&pu8SramBuf, bH);
    if (pu8SramBuf)
    {
        for (u32Byte = 0; u32Byte < HAL_SCL_SYSFS_HVSP_TBL_SIZE; u32Byte++)
        {
            if (*stSramStr.argv[u32Byte] == '\0')
            {
                HAL_SCL_ERR("NULL pointer at [%d]\n", u32Byte);
                continue;
            }
            u32Value = CamOsStrtol((char *)stSramStr.argv[u32Byte], NULL, 16);
            pu8SramBuf[u32Byte] = u32Value;
        }
    }
    else
    {
        HAL_SCL_ERR("[%s @ %d] Allocate Buffer Fail [%s]\n", __FUNCTION__, 229, pu8FileName);
    }

EXIT:
    if (stSramStr.argv)
    {
        CamOsMemRelease(stSramStr.argv);
    }
    if (pu8FileBuf)
    {
        CamOsMemRelease(pu8FileBuf);
    }
}

static inline MI_U32 _HAL_SCL_SYSFS_PrintProc(char *buf, MI_U16 u16Id)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    MHalVpeDmaPort_e enPortId;
    MI_U16 u16AllId;

    str += CamOsSnprintf(str, end - str, "========== All Insts ==========\n");
    for (u16AllId = 0; u16AllId < g_u16CtxCnt; u16AllId++)
    {
        if (g_astCtxTbl[u16AllId].bUsed)
        {
            str += CamOsSnprintf(str, end - str, "%d ", u16AllId);
        }
    }
    str += CamOsSnprintf(str, end - str, "\n");
    if (g_astCtxTbl[u16Id].bUsed)
    {
        str += CamOsSnprintf(str, end - str, "========== Inst [%d] ==========\n", u16Id);
        str += CamOsSnprintf(str, end - str, "%-5s%-5s%-6s%-9s%-5s%-5s\n", "iMod", "iDev", "oMod", "Cmdq", "halM",
                             "Exec");
        str += CamOsSnprintf(str, end - str, "%-5d%-5d0x%-4x%08px %-5d%-5d\n", g_astCtxTbl[u16Id].enInMode,
                             g_astCtxTbl[u16Id].enInDev, g_astCtxTbl[u16Id].enOutMode,
                             g_astCtxTbl[u16Id].pvCmdqHandler, g_astCtxTbl[u16Id].enHalInMode,
                             g_astCtxTbl[u16Id].bExec);
        str += CamOsSnprintf(str, end - str, "\n");
        str += CamOsSnprintf(str, end - str, "%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s%-5s\n",
                             "Port", "CrpE", "CrpX", "CrpY", "CrpW", "CrpH", "DdaW", "DdaH", "W", "H", "Filt", "BwEn",
                             "BwX", "Mir", "Flip", "Type", "Comp", "Fmt", "EncN", "Crc");
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
        {
            if (g_astCtxTbl[u16Id].enOutMode & (1 << enPortId))
            {
                str += CamOsSnprintf(str, end - str, "%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d%-5d\n",
                                     enPortId, g_astCtxTbl[u16Id].astPreCrop[enPortId].stCropInfo.bCropEn,
                                     g_astCtxTbl[u16Id].astPreCrop[enPortId].stCropInfo.stCropWin.u16X,
                                     g_astCtxTbl[u16Id].astPreCrop[enPortId].stCropInfo.stCropWin.u16Y,
                                     g_astCtxTbl[u16Id].astPreCrop[enPortId].stCropInfo.stCropWin.u16Width,
                                     g_astCtxTbl[u16Id].astPreCrop[enPortId].stCropInfo.stCropWin.u16Height,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].u16DdaOutW,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].u16DdaOutH,
                                     g_astCtxTbl[u16Id].astSize[enPortId].u16Width,
                                     g_astCtxTbl[u16Id].astSize[enPortId].u16Height,
                                     g_astCtxTbl[u16Id].astSize[enPortId].stCfg.enType,
                                     g_astCtxTbl[u16Id].astSize[enPortId].bByteWriteEn,
                                     g_astCtxTbl[u16Id].astSize[enPortId].u16HStart,
                                     g_astCtxTbl[u16Id].astMirFlip[enPortId].bMirror,
                                     g_astCtxTbl[u16Id].astMirFlip[enPortId].bFlip,
                                     g_astCtxTbl[u16Id].astDma[enPortId].enWdmaType,
                                     g_astCtxTbl[u16Id].astDma[enPortId].enCompress,
                                     g_astCtxTbl[u16Id].astDma[enPortId].enFormat,
                                     g_astCtxTbl[u16Id].astDma[enPortId].enEncDevNum,
                                     g_astCtxTbl[u16Id].astDma[enPortId].enCrc);
            }
        }
        str += CamOsSnprintf(str, end - str, "\n");
        str += CamOsSnprintf(str, end - str, "%-5s%-5s%-9s%-9s%-9s%-5s%-5s%-5s%-9s%-9s%-9s%-9s%-9s%-9s\n", "Port",
                             "BufE", "Adr0", "Adr1", "Adr2", "Std0", "Std1", "Std2", "Start0", "Start1", "Start2",
                             "End0", "End1", "End2");
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
        {
            if (g_astCtxTbl[u16Id].enOutMode & (1 << enPortId))
            {
                str += CamOsSnprintf(str, end - str, "%-5d%-5d%08llx %08llx %08llx %-5d%-5d%-5d%08llx %08llx %08llx %08llx %08llx %08llx \n",
                                     enPortId, g_astCtxTbl[u16Id].astBuf[enPortId].bEn,
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyAddr[0],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyAddr[1],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyAddr[2],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u32Stride[0],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u32Stride[1],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u32Stride[2],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyRingStartAddr[0],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyRingStartAddr[1],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyRingStartAddr[2],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyEndAddr[0],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyEndAddr[1],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64PhyEndAddr[2]);
            }
        }
        str += CamOsSnprintf(str, end - str, "\n");
        str += CamOsSnprintf(str, end - str, "%-5s%-9s%-9s%-9s%-9s%-9s%-9s%-5s%-5s%-5s%-5s\n", "Port", "HdrAdr0",
                             "HdrAdr1", "HdrAdr2", "HSz0", "HSz1", "HSz2", "BufH", "BufS", "FIdx", "CIdx");
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
        {
            if (g_astCtxTbl[u16Id].enOutMode & (1 << enPortId))
            {
                str += CamOsSnprintf(str, end - str, "%-5d%08llx %08llx %08llx %08llx %08llx %08llx %-5d%-5d%-5d%-5d\n",
                                     enPortId, g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64HeaderBaseAddr[0],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64HeaderBaseAddr[1],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64HeaderBaseAddr[2],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64HeaderSize[0],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64HeaderSize[1],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u64HeaderSize[2],
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u16RingBufHeight,
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u16RingBufStartLine,
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u16FrameIdx,
                                     g_astCtxTbl[u16Id].astBuf[enPortId].stBufferInfo.u16ChnIdx);
            }
        }
        str += CamOsSnprintf(str, end - str, "\n");
        str += CamOsSnprintf(str, end - str, "%-5s%-5s%-5s%-5s%-6s%-6s%-5s%-6s%-6s%-5s%-5s%-6s\n", "Port", "Pln",
                             "JpeL", "VenL", "HFixE", "HFixI", "HBcE", "VFixE", "VFixI", "VBcE", "LbEn", "BypEn");
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
        {
            if (g_astCtxTbl[u16Id].enOutMode & (1 << enPortId))
            {
                str += CamOsSnprintf(str, end - str, "%-5d%-5d%-5d%-5d%-6d%-6d%-5d%-6d%-6d%-5d%-5d%-6d\n", enPortId,
                                     g_astCtxTbl[u16Id].au16Plane[enPortId], g_astCtxTbl[u16Id].abJpeUnlock[enPortId],
                                     g_astCtxTbl[u16Id].abVencUnlock[enPortId],
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].bHvspHFixedTblEn,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].u8HvspHFixedTblId,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].bHvspHBicubicEn,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].bHvspVFixedTblEn,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].u8HvspVFixedTblId,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].bHvspVBicubicEn,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].bLineBufMd,
                                     g_astCtxTbl[u16Id].astHalSizeCfg[enPortId].bHvspBypassEn);
            }
        }
    }

    return str - buf;
}

static inline ssize_t _HAL_SCL_SYSFS_ClkStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;
        MI_U32 u32ClkId;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        u32ClkId = CamOsStrtol((char *)stStrCfg.argv[0], NULL, 10);
        HAL_SCL_MODULE_SetClk(u32ClkId);
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_ClkShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    HAL_SCL_Clk_Config_t *pstClkCfg = HAL_SCL_CLK_GetClkCfg();
    MI_U32 u32ClkId;
    MI_BOOL bMatch = false;

    for (u32ClkId = 0; u32ClkId <= pstClkCfg->u32MaxClkIdx; u32ClkId++)
    {
        if (u32ClkId == pstClkCfg->u32MaxClkIdx)
        {
            if (!bMatch)
            {
                str += CamOsSnprintf(str, end - str, "UNKNOWN CLOCK ID [%u] <-------\n", pstClkCfg->u32CurClkIdx);
            }
        }
        else
        {
            str += CamOsSnprintf(str, end - str, "[%d] %u", u32ClkId, pstClkCfg->au32ClkRateHz[u32ClkId]);
            if (u32ClkId == pstClkCfg->u32CurClkIdx)
            {
                bMatch = true;
                str += CamOsSnprintf(str, end - str, " <-------");
            }
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return str - buf;
}

static DEVICE_ATTR(clk, 0644, _HAL_SCL_SYSFS_ClkShow, _HAL_SCL_SYSFS_ClkStore);

static inline ssize_t _HAL_SCL_SYSFS_LimitRangeEnStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;
        MI_U32 u32En;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        u32En = CamOsStrtol((char *)stStrCfg.argv[0], NULL, 10);
        g_bLimitRangeEn = u32En;
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_LimitRangeEnShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "%d\n", g_bLimitRangeEn);

    return str - buf;
}

static DEVICE_ATTR(limitRangeEn, 0644, _HAL_SCL_SYSFS_LimitRangeEnShow, _HAL_SCL_SYSFS_LimitRangeEnStore);

static inline ssize_t _HAL_SCL_SYSFS_DebugMessageStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        g_u32DbgMsgLv = CamOsStrtol((char *)stStrCfg.argv[0], NULL, 16);
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_DebugMessageShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "0x%x\n", g_u32DbgMsgLv);

    return str - buf;
}

static DEVICE_ATTR(dbgmg, 0644, _HAL_SCL_SYSFS_DebugMessageShow, _HAL_SCL_SYSFS_DebugMessageStore);

static inline ssize_t _HAL_SCL_SYSFS_FuncStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;
        MI_U8 *pu8FuncType;
        MI_U8 u8Val;
        HAL_SCL_COMMON_FuncType_e enFuncType;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        if (stStrCfg.argc < 2)
        {
            HAL_SCL_ERR("[%s] echo [type] [value]\n", __FUNCTION__);
            CamOsMemRelease(ppArgv);
            return n;
        }
        pu8FuncType = stStrCfg.argv[0];
        u8Val = CamOsStrtol((char *)stStrCfg.argv[1], NULL, 10);
        if (!strcmp((char *)pu8FuncType, "reset"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_RESET;
        }
        else if (!strcmp((char *)pu8FuncType, "jpe2sc"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_JPE2SC_RDY;
        }
        else if (!strcmp((char *)pu8FuncType, "ven2sc"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_VEN2SC_RDY;
        }
        else if (!strcmp((char *)pu8FuncType, "ddaen"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_DDA_EN;
        }
        else if (!strcmp((char *)pu8FuncType, "ddahthmult"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_DDA_HTH_MULT;
        }
        else if (!strcmp((char *)pu8FuncType, "ddahthdiv"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_DDA_HTH_DIV;
        }
        else if (!strcmp((char *)pu8FuncType, "ddavthmult"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_DDA_VTH_MULT;
        }
        else if (!strcmp((char *)pu8FuncType, "ddavthdiv"))
        {
            enFuncType = E_HAL_SCL_COMMON_FUNC_DDA_VTH_DIV;
        }
        else
        {
            HAL_SCL_ERR("[%s @ %d] Type [%s] error!\n", __FUNCTION__, 495, pu8FuncType);
            CamOsMemRelease(ppArgv);
            return n;
        }
        g_au8Func[enFuncType] = u8Val;
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_FuncShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    HAL_SCL_COMMON_FuncType_e enFuncType;

    for (enFuncType = E_HAL_SCL_COMMON_FUNC_RESET; enFuncType < E_HAL_SCL_COMMON_FUNC_MAX; enFuncType++)
    {
        str += CamOsSnprintf(str, end - str, "(%13s) [%d]\n", HAL_SCL_SYSFS_FUNC_NAME(enFuncType), g_au8Func[enFuncType]);
    }

    return str - buf;
}

static DEVICE_ATTR(func, 0644, _HAL_SCL_SYSFS_FuncShow, _HAL_SCL_SYSFS_FuncStore);

static inline ssize_t _HAL_SCL_SYSFS_ProcStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;
        MI_U16 u16CtxId;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        u16CtxId = CamOsStrtol((char *)stStrCfg.argv[0], NULL, 10);
        if (u16CtxId >= HAL_SCL_SYSFS_CTX_MAX)
        {
            u16CtxId = HAL_SCL_SYSFS_CTX_MAX - 1;
            HAL_SCL_ERR("[%s @ %d] Max id is %d! Force set to max!\n", __FUNCTION__, 539, HAL_SCL_SYSFS_CTX_MAX - 1);
        }
        g_u16CurCtxId = u16CtxId;
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_ProcShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    MI_U32 u32Ret;

    u32Ret = _HAL_SCL_SYSFS_PrintProc(buf, g_u16CurCtxId);

    return u32Ret;
}

static DEVICE_ATTR(proc, 0644, _HAL_SCL_SYSFS_ProcShow, _HAL_SCL_SYSFS_ProcStore);

static inline ssize_t _HAL_SCL_SYSFS_HvspStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    MI_U16 u16Port;
    MI_BOOL bUp;

    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        if (stStrCfg.argc == 4)
        {
            if (strncmp((char *)stStrCfg.argv[0], "hvsp", 4))
            {
                HAL_SCL_ERR("[%s] Parameter fail! [%s]\n", __FUNCTION__, stStrCfg.argv[0]);
                CamOsMemRelease(ppArgv);
                return n;
            }
            u16Port = CamOsStrtol((char *)stStrCfg.argv[0] + 4, NULL, 10);
            bUp = !strcmp((char *)stStrCfg.argv[1], "up") ? true : false;
            _HAL_SCL_SYSFS_SetHvspSramBuffer(u16Port, bUp, stStrCfg.argv[2], false);
            _HAL_SCL_SYSFS_SetHvspSramBuffer(u16Port, bUp, stStrCfg.argv[3], true);
        }
        else
        {
            HAL_SCL_ERR("[%s @ %d] echo [hvspId] [up/down] [file_path_v] [file_path_h]\n", __FUNCTION__, 600);
        }
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_HvspShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "echo [hvspId] [up/down] [file_path_v] [file_path_h]\n");

    return str - buf;
}

static DEVICE_ATTR(hvsp, 0644, _HAL_SCL_SYSFS_HvspShow, _HAL_SCL_SYSFS_HvspStore);

static inline ssize_t _HAL_SCL_SYSFS_IntsStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (buf)
    {
        HAL_SCL_SYSFS_StringCfg_t stStrCfg;
        MI_U8 **ppArgv;

        stStrCfg.argv = CamOsMemAlloc(HAL_SCL_SYSFS_ARGV_SIZE);
        ppArgv = stStrCfg.argv;
        _HAL_SCL_SYSFS_SplitString((MI_U8 *)buf, &stStrCfg);
        if (!strcmp((char *)stStrCfg.argv[0], "isp"))
        {
            g_enMode = E_HAL_SCL_COMMON_INMODE_ISP;
        }
        else if (!strcmp((char *)stStrCfg.argv[0], "vif"))
        {
            g_enMode = E_HAL_SCL_COMMON_INMODE_VIF;
        }
        else if (!strcmp((char *)stStrCfg.argv[0], "rdma"))
        {
            g_enMode = E_HAL_SCL_COMMON_INMODE_RDMA;
        }
        else if (!strcmp((char *)stStrCfg.argv[0], "rdma1"))
        {
            g_enMode = E_HAL_SCL_COMMON_INMODE_RDMA1;
        }
        else
        {
            HAL_SCL_ERR("[%s] Parameter error! [%s]", __FUNCTION__, stStrCfg.argv[0]);
        }
        CamOsMemRelease(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t _HAL_SCL_SYSFS_IntsShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    HAL_SCL_IRQ_Type_e enType;

    str += CamOsSnprintf(str, end - str, "%-10s[%d]\n", "Mode", g_enMode);
    str += CamOsSnprintf(str, end - str, "%-10s[%d]\n", "Process", HAL_SCL_COMMON_RIU(HAL_SCL_COMMON_FENCE_REG(g_enMode)));
    for (enType = E_HAL_SCL_IRQ_VSYNC; enType < E_HAL_SCL_IRQ_MAX; enType++)
    {
        str += CamOsSnprintf(str, end - str, "%-10s[%d]\n",
                             (enType == E_HAL_SCL_IRQ_VSYNC)  ? "Vsync"
                             : (enType == E_HAL_SCL_IRQ_DONE) ? "Done"
                                                              : "CrcFail",
                             g_astIrqSt[g_enMode].u16IrqCnt[enType]);
    }
    str += CamOsSnprintf(str, end - str, "======= Time =======\n");
    str += CamOsSnprintf(str, end - str, "%-16s[%d] us\n", "Process-Process", g_astIrqSt[g_enMode].u64CurProcDiffProcTime);
    str += CamOsSnprintf(str, end - str, "%-16s[%d] us\n", "Vsync-Done", g_astIrqSt[g_enMode].u64CurVsyncDiffDoneTime);
    str += CamOsSnprintf(str, end - str, "%-16s[%d.%d]\n", "SW FPS", g_astIrqSt[g_enMode].u16SwFps100x / 100,
                         g_astIrqSt[g_enMode].u16SwFps100x % 100);
    str += CamOsSnprintf(str, end - str, "%-16s[%d.%d]\n", "HW FPS", g_astIrqSt[g_enMode].u16HwFps100x / 100,
                         g_astIrqSt[g_enMode].u16HwFps100x % 100);

    return str - buf;
}

static DEVICE_ATTR(ints, 0644, _HAL_SCL_SYSFS_IntsShow, _HAL_SCL_SYSFS_IntsStore);

void HAL_SCL_SYSFS_Init(void *pvDev)
{
    struct device *pstDev = (struct device *)pvDev;

    CamDeviceCreateFile(pstDev, &dev_attr_clk);
    CamDeviceCreateFile(pstDev, &dev_attr_limitRangeEn);
    CamDeviceCreateFile(pstDev, &dev_attr_dbgmg);
    CamDeviceCreateFile(pstDev, &dev_attr_func);
    CamDeviceCreateFile(pstDev, &dev_attr_proc);
    CamDeviceCreateFile(pstDev, &dev_attr_hvsp);
    CamDeviceCreateFile(pstDev, &dev_attr_ints);
}
