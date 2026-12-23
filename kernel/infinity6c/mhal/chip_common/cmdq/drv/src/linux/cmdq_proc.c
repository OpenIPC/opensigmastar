#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_cmdq.h"
#include "../../inc/drv_cmdq.h"
#include "../../../hal/infinity6c/inc/hal_cmdq_dbg.h"
#include "../../../hal/infinity6c/inc/hal_cmdq_reg.h"
#include "../../inc/drvcmdq_stat.h"
#include "../../../hal/infinity6c/inc/hal_cmdq.h"
#include "../../inc/linux/cmdq_proc.h"
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

#define CMDQ_PROC_NUMBER_MAX    12
#define CMDQ_PROC_DUMP_ALL      12
#define CMDQ_PROC_MCU_CLK       432

#define CMDQ_PROC_CMD_NULL      0x00
#define CMDQ_PROC_CMD_WRITE     0x10
#define CMDQ_PROC_CMD_WRITE_INT 0x11
#define CMDQ_PROC_CMD_WAIT      0x20
#define CMDQ_PROC_CMD_POLLEQ    0x30
#define CMDQ_PROC_CMD_POLLNEQ   0xB0

extern CmdqInterfacePriv_t g_drvCmdPriv[CMDQ_PROC_NUMBER_MAX];
extern DrvCmdqStatInfo_t g_drvCmdqStatInfo[CMDQ_PROC_NUMBER_MAX];
extern char g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_MAX][10];
extern RegCmdqCtrl_t *g_cmdqCtrl[CMDQ_PROC_NUMBER_MAX];

void *MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, ss_miu_addr_t PhyBufAddr);

inline u32 CmdqProcReg32R(Reg32_t *reg);
static int _CmdqDbglvlProcShow(struct seq_file *m, void *v);
static int _CmdqDbglvlProcOpen(struct inode *inode, struct file *file);
static ssize_t _CmdqDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static inline void _CmdqDumpHalRegProcShow(struct seq_file *m, void *v, u32 eIpNum);
static int _CmdqDumpCtxProcShow(struct seq_file *m, void *v);
static int _CmdqDumpCtxProcOpen(struct inode *inode, struct file *file);
static int _CmdqDumpFinalCmdProcShow(struct seq_file *m, void *v);
static int _CmdqDumpFinalCmdProcOpen(struct inode *inode, struct file *file);
static int _CmdqDumpAllCmdProcShow(struct seq_file *m, void *v);
static int _CmdqDumpAllBufProcShow(struct seq_file *m, void *v);
static int _CmdqDumpAllCmdProcOpen(struct inode *inode, struct file *file);
static int _CmdqDumpAllBufProcOpen(struct inode *inode, struct file *file);
static ssize_t _CmdqDumpAllProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static ssize_t _CmdqDumpAllBufProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int _CmdqIrqEvtProcShow(struct seq_file *m, void *v);
static int _CmdqIrqEvtProcOpen(struct inode *inode, struct file *file);
static ssize_t _CmdqIrqEvtProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static void _CmdqStatParseCmd(struct seq_file *m, u16 *pCmdPoint);
static void _CmdqDumpCommand(CmdqInterfacePriv_t *pPrivData, struct seq_file *m, ss_miu_addr_t pPhyStart, ss_miu_addr_t pPhyEnd);
static int _CmdqStatProcShow(struct seq_file *m, void *v);
static int _CmdqStatProcOpen(struct inode *inode, struct file *file);
static ssize_t _CmdqStatProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int _CmdqRunPosProcShow(struct seq_file *m, void *v);
static int _CmdqRunPosProcOpen(struct inode *inode, struct file *file);
static ssize_t _CmdqRunPosProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int _CmdqTimeoutProcShow(struct seq_file *m, void *v);
static int _CmdqTimeoutProcOpen(struct inode *inode, struct file *file);
static ssize_t _CmdqTimeoutProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);

u32 g_initCmdqProc = 0;
u32 g_cmdqDumEngine = 0;
u32 g_cmdqPara[4] = {0};
u32 g_cmdqProcTimeoutPara[2] = {0};

struct proc_dir_entry *g_pRootCmdqDir;

inline u32 CmdqProcReg32R(Reg32_t *reg)
{
    u32 value;

    value = reg->H << 16;
    value |= reg->L;
    return value;
}

static int _CmdqDbglvlProcShow(struct seq_file *m, void *v)
{
    seq_printf(m, "0:disbale 1: lv1 2:lv2 4:lv3 7:all\n");
    seq_printf(m, "dbglvl = 0x%08x\n", g_cmdqDbgLvl);
    return 0;
}

static int _CmdqDbglvlProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqDbglvlProcShow, NULL);
}

static ssize_t _CmdqDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    if (sscanf(buf, "%li", &val) != 1)
    {
        printk(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        g_cmdqDbgLvl = val;
    }
    return strnlen(buf, len);
}

static const struct proc_ops g_cmdqDbglvlProcOps = {
    .proc_open = _CmdqDbglvlProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqDbglvlProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static inline void _CmdqDumpHalRegProcShow(struct seq_file *m, void *v, u32 eIpNum)
{
    seq_printf(m, "*************************************************************\n");
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqEnable,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnable));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqTrigMode,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdStPtr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdStPtr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdEndPtr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdEndPtr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqSwWrMiWadr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqSwWrMiWadr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqRdMiRadr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqRdMiRadr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqBufRadrWadr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqBufRadrWadr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqFrom0x0fTo0x0e,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqFrom0x0fTo0x0e));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqLengthReadMode,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqLengthReadMode));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqMaskSetting,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqMaskSetting));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqWaitTrig,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqWaitTrig));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqForceSkip,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqForceSkip));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdModeEnable,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdModeEnable));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqOneStepTrig,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqOneStepTrig));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdReplaceDat2and3,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdReplaceDat2and3));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDebugSel,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqDebugSel));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDmaStateRbCmd,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqDmaStateRbCmd));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdSelDecodeState,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdSelDecodeState));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdPtrVld,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdPtrVld));
    seq_printf(m, "tb irq clr = 0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqTrigBusIrqClr,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigBusIrqClr));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqHwDummy,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqHwDummy));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDummy,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqDummy));
    seq_printf(m, "0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDummy,
               CmdqProcReg32R(&g_cmdqCtrl[eIpNum]->cmdqDummy));
}

static int _CmdqDumpCtxProcShow(struct seq_file *m, void *v)
{
    int i;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;

    seq_printf(m, "-- Total %d CMDQ HW Ver:%s---------------------------------------------\n", CMDQ_PROC_NUMBER_MAX,
               "V1.4");
    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        if (g_drvCmdPriv[i].bUsed)
        {
            seq_printf(m, " ====================================================== CMDQ #%d ===============\n", i);
            seq_printf(m, " Mode: (%d-%d-%d)DRVID(%d-%d)\n", g_drvCmdPriv[i].nCmdMode, g_drvCmdPriv[i].bForceRIU,
                       g_drvCmdPriv[i].bUsed, g_drvCmdPriv[i].CmdqIpId, g_drvCmdPriv[i].nCmdqDrvIpId);
            seq_printf(m, " Basis: miu        size         phyadr -     viradr \n");
            seq_printf(m, "        0x%8lx      0x%8x        0x%08llx - 0x%08lx \n", g_drvCmdPriv[i].nCmdqRiuBase,
                       g_drvCmdPriv[i].tCmdqBuf.nBufSize, g_drvCmdPriv[i].tCmdqBuf.BufPhy,
                       (unsigned long)g_drvCmdPriv[i].tCmdqBuf.BufVir);
            s = g_drvCmdPriv[i].tCmdqInfo.pBufStart;
            e = g_drvCmdPriv[i].tCmdqInfo.pBufEnd;
            w = g_drvCmdPriv[i].tCmdqInfo.pBufWrite;
            r = (ss_miu_addr_t)HalCmdqReadPointer(i) << 4;
            seq_printf(m, "s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", s, e, w, r);
            seq_printf(m, "fire_w,total_cnt,current_cnt: 0x%08llx,%d,%d\n", g_drvCmdPriv[i].tCmdqInfo.pBufFireWriteHw,
                       g_drvCmdPriv[i].tCmdqInfo.nTotalCmdCount, g_drvCmdPriv[i].tCmdqInfo.nCurCmdCount);
            _CmdqDumpHalRegProcShow(m, v, i);
        }
    }
    seq_printf(m, "-- CMDQ Dump Context ----------------------------------------------------------\n");
    return 0;
}

static int _CmdqDumpCtxProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqDumpCtxProcShow, NULL);
}

static const struct proc_ops g_cmdqDumpCtxProcOps = {
    .proc_open = _CmdqDumpCtxProcOpen,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int _CmdqDumpFinalCmdProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 commandBit15To0;
    u32 commandBit31To16;
    u32 commandBit55To32;
    u32 commandBit63To56;
    u32 i;

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &g_drvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            commandBit15To0 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x00000);
            commandBit31To16 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x10000);
            commandBit55To32 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x20000);
            commandBit63To56 = HalCmdqErrorCommand(pPrivData->nCmdqDrvIpId, 0x30000);
            MDrvCmdqAnalysisCrashCommand(pPrivData, commandBit63To56, commandBit55To32, commandBit31To16,
                                         commandBit15To0, true);
        }
    }
    return 0;
}

static int _CmdqDumpFinalCmdProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqDumpFinalCmdProcShow, NULL);
}

static const struct proc_ops g_cmdqDumpFinalCmdProcOps = {
    .proc_open = _CmdqDumpFinalCmdProcOpen,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int _CmdqDumpAllCmdProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nCmdCnt;
    u16 *pCmdPoint;
    u16 *pVirLastBufwrite;
    u16 *pVirStartBufwrite;
    u16 *pVirEndBufwrite;
    u16 *pVirBufwrite;

    if (g_cmdqDumEngine == CMDQ_PROC_DUMP_ALL)
    {
        if (!g_drvCmdPriv[0].bUsed || !g_drvCmdPriv[0].tCmdqBuf.BufVir)
        {
            return 0;
        }
        nCmdCnt = 0;
        pCmdPoint = (u16 *)g_drvCmdPriv[0].tCmdqBuf.BufVir;
        seq_printf(m, "[CMDQ_all]\033[35mpCmdPoint: %08lx, size: %08lx \033[m\n",
                   (unsigned long)g_drvCmdPriv[0].tCmdqBuf.BufVir, (unsigned long)g_drvCmdPriv[0].tCmdqBuf.nBufSize);
        for (; (uintptr_t)pCmdPoint < (uintptr_t)g_drvCmdPriv[0].tCmdqBuf.BufVir + g_drvCmdPriv[0].tCmdqBuf.nBufSize;
             pCmdPoint += 4)
        {
            seq_printf(m, "[CMDQ_all]\033[35mCommand[%d]: %04x, %04x, %04x, %04x \033[m\n", nCmdCnt, pCmdPoint[0],
                       pCmdPoint[1], pCmdPoint[2], pCmdPoint[3]);
            nCmdCnt++;
        }
        return 0;
    }
    if (g_cmdqDumEngine > CMDQ_PROC_DUMP_ALL)
    {
        printk("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
        return 0;
    }

    pPrivData = &g_drvCmdPriv[g_cmdqDumEngine];
    if (!pPrivData->bUsed)
    {
        return 0;
    }

    pVirStartBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufStart);
    pVirLastBufwrite = pVirStartBufwrite;
    if (pPrivData->tCmdqInfo.pBufLastFireWriteHw)
    {
        pVirLastBufwrite =
            (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufLastFireWriteHw << 4);
    }
    pVirEndBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufEnd);
    if (!pPrivData->tCmdqInfo.pBufFireWriteHw)
    {
        printk("[CMDQ]CMDQ(%d) no fire yet\n", g_cmdqDumEngine);
        return 0;
    }
    pVirBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufFireWriteHw << 4);

    if (pVirLastBufwrite < pVirBufwrite)
    {
        for (pCmdPoint = pVirLastBufwrite; pCmdPoint < pVirBufwrite; pCmdPoint += 4)
        {
            MDrvCmdqAnalysisCrashCommand(pPrivData, pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], true);
        }
    }
    else if (pVirLastBufwrite > pVirBufwrite)
    {
        for (pCmdPoint = pVirLastBufwrite; pCmdPoint < pVirEndBufwrite; pCmdPoint += 4)
        {
            MDrvCmdqAnalysisCrashCommand(pPrivData, pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], true);
        }
        for (pCmdPoint = pVirStartBufwrite; pCmdPoint < pVirBufwrite; pCmdPoint += 4)
        {
            MDrvCmdqAnalysisCrashCommand(pPrivData, pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], true);
        }
    }
    return 0;
}

static int _CmdqDumpAllBufProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nCmdCnt;
    u16 *pCmdPoint;
    u16 *pVirStartBufwrite;
    u16 *pVirEndBufwrite;

    if (g_cmdqDumEngine == CMDQ_PROC_DUMP_ALL)
    {
        if (!g_drvCmdPriv[0].bUsed || !g_drvCmdPriv[0].tCmdqBuf.BufVir)
        {
            return 0;
        }
        nCmdCnt = 0;
        pCmdPoint = (u16 *)g_drvCmdPriv[0].tCmdqBuf.BufVir;
        seq_printf(m, "[CMDQ_all]\033[35mpCmdPoint: %08lx, size: %08lx \033[m\n",
                   (unsigned long)g_drvCmdPriv[0].tCmdqBuf.BufVir, (unsigned long)g_drvCmdPriv[0].tCmdqBuf.nBufSize);
        for (; (uintptr_t)pCmdPoint < (uintptr_t)g_drvCmdPriv[0].tCmdqBuf.BufVir + g_drvCmdPriv[0].tCmdqBuf.nBufSize;
             pCmdPoint += 4)
        {
            seq_printf(m, "[CMDQ_all]\033[35mCommand[%d]: %04x, %04x, %04x, %04x \033[m\n", nCmdCnt, pCmdPoint[0],
                       pCmdPoint[1], pCmdPoint[2], pCmdPoint[3]);
            nCmdCnt++;
        }
        return 0;
    }
    if (g_cmdqDumEngine > CMDQ_PROC_DUMP_ALL)
    {
        printk("[CMDQ]CMDQ num is ill(%d)\n", g_cmdqDumEngine);
        return 0;
    }

    pPrivData = &g_drvCmdPriv[g_cmdqDumEngine];
    if (!pPrivData->bUsed)
    {
        return 0;
    }

    pVirStartBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufStart);
    pVirEndBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPrivData->tCmdqInfo.pBufEnd);
    printk("[CMDQ(%d)]show all-area,[pVirStartBufwrite=(0x%lx)] [pVirEndBufwrite=(0x%lx)] \n", g_cmdqDumEngine,
           (unsigned long)pVirStartBufwrite, (unsigned long)pVirEndBufwrite);
    for (pCmdPoint = pVirStartBufwrite; pCmdPoint < pVirEndBufwrite; pCmdPoint += 4)
    {
        MDrvCmdqAnalysisCrashCommand(pPrivData, pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], true);
    }
    return 0;
}

static int _CmdqDumpAllCmdProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqDumpAllCmdProcShow, NULL);
}

static int _CmdqDumpAllBufProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqDumpAllBufProcShow, NULL);
}

static ssize_t _CmdqDumpAllProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    if (sscanf(buf, "%li", &val) != 1)
    {
        printk(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        if (val == 100)
        {
            g_cmdqDumEngine = CMDQ_PROC_DUMP_ALL;
        }
        else if (val >= CMDQ_PROC_NUMBER_MAX)
        {
            printk("[CMDQ]CMDQ num is ill(%lu)\n", val);
        }
        else
        {
            g_cmdqDumEngine = val;
        }
    }
    return strnlen(buf, len);
}

static ssize_t _CmdqDumpAllBufProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    if (sscanf(buf, "%li", &val) != 1)
    {
        printk(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        if (val == 100)
        {
            printk("Input 100 : debug and dump over cmdq data buffer \r\n");
            g_cmdqDumEngine = CMDQ_PROC_DUMP_ALL;
        }
        else if (val >= CMDQ_PROC_NUMBER_MAX)
        {
            printk("[CMDQ]CMDQ num is ill(%lu)\n", val);
        }
        else
        {
            g_cmdqDumEngine = val;
        }
    }
    return strnlen(buf, len);
}

static const struct proc_ops g_cmdqDumpAllCmdProcOps = {
    .proc_open = _CmdqDumpAllCmdProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqDumpAllProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static const struct proc_ops g_cmdqDumpAllBufProcOps = {
    .proc_open = _CmdqDumpAllBufProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqDumpAllBufProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int _CmdqIrqEvtProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 i;
    u16 nIrqMsk;

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &g_drvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            nIrqMsk = HalCmdqGetIsrMsk(pPrivData->nCmdqDrvIpId);
            seq_printf(m, "[CMDQ_%d] IrqMask: %04x\n", i, nIrqMsk);
        }
    }
    seq_printf(m, "[CMDQ_%d] echo cmdqId Mask (0x1:poll neq 0x2:poll eq 0x4:wait 0x8:write)\n", g_cmdqDumEngine);
    return 0;
}

static int _CmdqIrqEvtProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqIrqEvtProcShow, NULL);
}

static ssize_t _CmdqIrqEvtProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned int val;
    CmdqInterfacePriv_t *pPrivData;
    u32 i;
    u32 nIrqMsk;

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    if (sscanf(buf, "%x", &val) != 1)
    {
        printk(": %s is not in hex or decimal form.\n", buf);
        return strnlen(buf, len);
    }

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &g_drvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            nIrqMsk = HalCmdqGetIsrMsk(pPrivData->nCmdqDrvIpId);
            if (val & 0x1)
            {
                nIrqMsk |= 0x100;
            }
            else
            {
                nIrqMsk &= ~0x100;
            }
            if (val & 0x2)
            {
                nIrqMsk |= 0x200;
            }
            else
            {
                nIrqMsk &= ~0x200;
            }
            if (val & 0x4)
            {
                nIrqMsk |= 0x400;
            }
            else
            {
                nIrqMsk &= ~0x400;
            }
            if (val & 0x8)
            {
                nIrqMsk |= 0x1000;
            }
            else
            {
                nIrqMsk &= ~0x1000;
            }
            HalCmdqSetIsrMsk(pPrivData->nCmdqDrvIpId, nIrqMsk);
        }
    }
    return strnlen(buf, len);
}

static const struct proc_ops g_cmdqIrqEvtProcOps = {
    .proc_open = _CmdqIrqEvtProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqIrqEvtProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static void _CmdqStatParseCmd(struct seq_file *m, u16 *pCmdPoint)
{
    u8 cmd = pCmdPoint[3] >> 8;

    switch (cmd)
    {
        case CMDQ_PROC_CMD_NULL:
            seq_printf(m, "\t\033[32m        %10s\033[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_NULL]);
            break;
        case CMDQ_PROC_CMD_WRITE:
        case CMDQ_PROC_CMD_WRITE_INT:
            seq_printf(m, "\t\033[32m        %10s - Bank 0x%04x Offset 0x%02x = 0x%04x & ~(0x%04x) \033[m\n",
                       g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_WRITE],
                       (((pCmdPoint[3] & 0xFF) << 16) + pCmdPoint[2]) >> 7, pCmdPoint[2] & 0x7F, pCmdPoint[1],
                       pCmdPoint[0]);
            break;
        case CMDQ_PROC_CMD_WAIT:
            seq_printf(m, "\t\033[32m        %10s - Trigger Bus 0x%04x\033[m\n",
                       g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_WAIT], pCmdPoint[0]);
            break;
        case CMDQ_PROC_CMD_POLLEQ:
            seq_printf(m, "\t\033[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \033[m\n",
                       g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_POLLEQ],
                       (((pCmdPoint[3] & 0xFF) << 16) + pCmdPoint[2]) >> 7, pCmdPoint[2] & 0x7F, pCmdPoint[1],
                       pCmdPoint[0]);
            break;
        case CMDQ_PROC_CMD_POLLNEQ:
            seq_printf(m, "\t\033[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \033[m\n",
                       g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_POLLNEQ],
                       (((pCmdPoint[3] & 0xFF) << 16) + pCmdPoint[2]) >> 7, pCmdPoint[2] & 0x7F, pCmdPoint[1],
                       pCmdPoint[0]);
            break;
        default:
            seq_printf(m, "\t\033[32m        %10s\033[m\n", g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_INVALID]);
            break;
    }
}

static void _CmdqDumpCommand(CmdqInterfacePriv_t *pPrivData, struct seq_file *m, ss_miu_addr_t pPhyStart,
                             ss_miu_addr_t pPhyEnd)
{
    u16 *pCmdPoint;
    u16 *pVirStartBufwrite;
    u16 *pVirEndBufwrite;

    pVirStartBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPhyStart);
    pVirEndBufwrite = (u16 *)MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPhyEnd);
    for (pCmdPoint = pVirStartBufwrite; pCmdPoint < pVirEndBufwrite; pCmdPoint += 4)
    {
        seq_printf(m, "\t[CMDQ_%d]\033[35mCommand[0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", g_cmdqDumEngine,
                   (unsigned long)pCmdPoint, pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
        _CmdqStatParseCmd(m, pCmdPoint);
    }
}

static int _CmdqStatProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 i;
    u32 j;
    u32 idxBufLast;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    u32 pointerFifo;
    unsigned long nBufDepth;
    ss_miu_addr_t bufWritePrev;
    unsigned long nCmdCntAccumulate = 0;
    bool bBufOverwrite;

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &g_drvCmdPriv[i];
        if (!pPrivData->bUsed)
        {
            continue;
        }
        seq_printf(m, "[CMDQ_%d]\n", i);
        if (g_drvCmdqStatInfo[i].stKickHist.nCurrIdx == 0)
        {
            idxBufLast = g_drvCmdqStatInfo[i].stKickHist.nMaxHistCount - 1;
        }
        else
        {
            idxBufLast = g_drvCmdqStatInfo[i].stKickHist.nCurrIdx - 1;
        }
        seq_printf(m, "  Kick History: (curr-max):(%d-%d)\n", g_drvCmdqStatInfo[i].stKickHist.nCurrIdx,
                   g_drvCmdqStatInfo[i].stKickHist.nMaxHistCount);
        s = pPrivData->tCmdqInfo.pBufStart;
        e = pPrivData->tCmdqInfo.pBufEnd;
        w = pPrivData->tCmdqInfo.pBufWrite;
        r = (ss_miu_addr_t)HalCmdqReadPointer(i) << 4;
        nBufDepth = (unsigned long)(e - s) >> 3;
        pointerFifo = HalCmdqBuffReadPointer(i);
        seq_printf(m, "    - buffer depth: %ld cmds\n", nBufDepth);
        seq_printf(m, "    - s,e,w,r: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", s, e, w, r);
        seq_printf(m, "    - sram w,r: %03d, %03d\n", pointerFifo & 0x7F, (pointerFifo >> 16) & 0x7);

        bBufOverwrite = false;
        j = idxBufLast;
        do
        {
            seq_printf(m, "    [%d]: 0x%08llx -> %6d cmds @ %ld.%ld\n", j,
                       g_drvCmdqStatInfo[i].stKickHist.BufLastFireWrite[j],
                       g_drvCmdqStatInfo[i].stKickHist.BufLastFireCount[j],
                       (long)g_drvCmdqStatInfo[i].stKickHist.stTimeStampFire[j].nSec,
                       (long)g_drvCmdqStatInfo[i].stKickHist.stTimeStampFire[j].nNanoSec);
            if (g_drvCmdqStatInfo[i].stKickHist.BufLastFireCount[j])
            {
                if (nCmdCntAccumulate + g_drvCmdqStatInfo[i].stKickHist.BufLastFireCount[j] > nBufDepth
                    || bBufOverwrite)
                {
                    seq_printf(m, "\t\033[35m - Buffer has been overwritten - \033[m\n");
                    bBufOverwrite = true;
                }
                else
                {
                    bufWritePrev = g_drvCmdqStatInfo[i].stKickHist.BufLastFireWrite[j]
                                   - g_drvCmdqStatInfo[i].stKickHist.BufLastFireCount[j] * 8;
                    if (bufWritePrev < s)
                    {
                        _CmdqDumpCommand(pPrivData, m, e - (s - bufWritePrev), e);
                        bufWritePrev = s;
                    }
                    _CmdqDumpCommand(pPrivData, m, bufWritePrev, g_drvCmdqStatInfo[i].stKickHist.BufLastFireWrite[j]);
                    nCmdCntAccumulate += g_drvCmdqStatInfo[i].stKickHist.BufLastFireCount[j];
                }
            }
            if (j == 0)
            {
                j = g_drvCmdqStatInfo[i].stKickHist.nMaxHistCount;
            }
            j--;
        } while (j != idxBufLast);

        seq_printf(m, "  CMD statistics:\n");
        for (j = 0; j < E_DRVCMDQSTAT_CMDTYPE_MAX; j++)
        {
            seq_printf(m, "    %10s: %6d\n", g_drvCmdqCmdStr[j], g_drvCmdqStatInfo[i].stCmdCount.nCmdCount[j]);
        }
    }
    return 0;
}

static int _CmdqStatProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqStatProcShow, NULL);
}

static ssize_t _CmdqStatProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned int eng;
    CmdqInterfacePriv_t *pPrivData;

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    if (sscanf(buf, "%x", &eng) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        if (eng >= CMDQ_PROC_NUMBER_MAX)
        {
            CamOsPrintf("[CMDQ]CMDQ num is ill(%u)\n", eng);
            return count;
        }
        pPrivData = &g_drvCmdPriv[eng];
        if (!pPrivData->bUsed)
        {
            return count;
        }
        CamOsPrintf("[CMDQ_%d] Reset cmdq statistics.\n", pPrivData->nCmdqDrvIpId);
        DrvCmdqStatClear(pPrivData->nCmdqDrvIpId);
    }
    return strnlen(buf, len);
}

static const struct proc_ops g_cmdqStatProcOps = {
    .proc_open = _CmdqStatProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqStatProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int _CmdqRunPosProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u16 *pCmdPoint;
    void *pVirStart;
    void *pVirEnd;
    void *pVirWp;
    void *pVirRp;
    void *pVirRunPos;
    void *pVirDumpStart;
    void *pVirDumpEnd;
    ss_miu_addr_t s;
    ss_miu_addr_t e;
    ss_miu_addr_t r;
    ss_miu_addr_t w;
    ss_miu_addr_t run_pos;
    ss_miu_addr_t tmp_r;
    ss_miu_addr_t fifo_w;
    ss_miu_addr_t fifo_r;
    ss_miu_addr_t fifo_curlen;
    u32 ch;
    u32 mode;
    uintptr_t cmdNum;
    unsigned long nBufDepth;

    seq_printf(m, "-------------------------------------\n");
    ch = g_cmdqPara[0];
    if (ch > CMDQ_PROC_NUMBER_MAX)
    {
        seq_printf(m, "[CMDQ PROC] Channel num is invalid (%d)\n", ch);
        return 0;
    }
    pPrivData = &g_drvCmdPriv[ch];
    if (!pPrivData->bUsed)
    {
        seq_printf(m, "[CMDQ PROC] CMDQ[%d] is not using\n", ch);
        return 0;
    }
    cmdNum = g_cmdqPara[2];
    if (cmdNum == 0)
    {
        seq_printf(m, "[CMDQ PROC] CMDQ[%d] command number is invalid (%d)\n", ch, cmdNum);
        return 0;
    }
    mode = g_cmdqPara[1];
    seq_printf(m, "[CMDQ PROC] CMDQ[%d]\n", ch);

    s = pPrivData->tCmdqInfo.pBufStart;
    e = pPrivData->tCmdqInfo.pBufEnd + 8;
    w = pPrivData->tCmdqInfo.pBufWrite;
    r = (ss_miu_addr_t)HalCmdqReadPointer(ch) << 4;
    fifo_w = HalCmdqBuffReadPointer(ch) & 0xFF;
    fifo_r = (HalCmdqBuffReadPointer(ch) >> 16) & 0xFF;
    if (fifo_w != fifo_r)
    {
        fifo_r = (fifo_r == 0) ? 0xFF : (fifo_r - 1);
    }
    if (fifo_w >= fifo_r)
    {
        fifo_curlen = fifo_w - fifo_r;
    }
    else
    {
        fifo_curlen = fifo_w + 0x100 - fifo_r;
    }
    tmp_r = (r >= s + 0x10) ? (r - 0x10) : e;
    if (tmp_r >= s + (fifo_curlen << 4))
    {
        run_pos = tmp_r - (fifo_curlen << 4);
    }
    else
    {
        run_pos = tmp_r + (e - s + 8) - (fifo_curlen << 4);
    }
    seq_printf(m, "[CMDQ PROC] s,e,w,r,run_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n", s, e, w, r, run_pos);

    pVirStart = MDrvCmdqTransPhyBuf2VirBuf(pPrivData, s);
    pVirEnd = MDrvCmdqTransPhyBuf2VirBuf(pPrivData, e);
    pVirWp = MDrvCmdqTransPhyBuf2VirBuf(pPrivData, w);
    pVirRp = MDrvCmdqTransPhyBuf2VirBuf(pPrivData, r);
    pVirRunPos = MDrvCmdqTransPhyBuf2VirBuf(pPrivData, run_pos);
    if (!pVirStart || !pVirEnd || !pVirWp || !pVirRp || !pVirRunPos)
    {
        seq_printf(m,
                   "[CMDQ PROC] Pointer is invalid ! vs,ve,vw,vr,vrun_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, "
                   "0x%08llx\n",
                   (u64)(uintptr_t)pVirStart, (u64)(uintptr_t)pVirEnd, (u64)(uintptr_t)pVirWp, (u64)(uintptr_t)pVirRp,
                   (u64)(uintptr_t)pVirRunPos);
        return 0;
    }
    seq_printf(m, "[CMDQ PROC] vs,ve,vw,vr,vrun_pos: 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx, 0x%08llx\n",
               (u64)(uintptr_t)pVirStart, (u64)(uintptr_t)pVirEnd, (u64)(uintptr_t)pVirWp, (u64)(uintptr_t)pVirRp,
               (u64)(uintptr_t)pVirRunPos);

    nBufDepth = (unsigned long)(e - s + 8) >> 3;
    seq_printf(m, "[CMDQ PROC] Buffer depth: %ld cmds\n", nBufDepth);
    if (cmdNum > nBufDepth)
    {
        seq_printf(m, "[CMDQ PROC] CMDQ[%d] command number (%d) is larger than buffer size (%d) \n", g_cmdqPara[0],
                   cmdNum, nBufDepth);
        return 0;
    }
    seq_printf(m, "[CMDQ PROC] Deubg Mode %d\n", mode);

    if (mode == 0)
    {
        if (pVirRunPos - pVirStart + 8 >= cmdNum * 8)
        {
            pVirDumpStart = pVirRunPos - cmdNum * 8 + 8;
            for (pCmdPoint = (u16 *)pVirDumpStart; (void *)pCmdPoint <= pVirRunPos; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
        }
        else
        {
            pVirDumpStart = pVirEnd - (cmdNum * 8 - (pVirRunPos - pVirStart + 8)) + 8;
            for (pCmdPoint = (u16 *)pVirDumpStart; (void *)pCmdPoint <= pVirEnd; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
            for (pCmdPoint = (u16 *)pVirStart; (void *)pCmdPoint <= pVirRunPos; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
        }
    }
    else if (mode == 1)
    {
        if (pVirEnd - pVirRunPos + 8 >= cmdNum * 8)
        {
            pVirDumpEnd = pVirRunPos + cmdNum * 8 - 8;
            for (pCmdPoint = (u16 *)pVirRunPos; (void *)pCmdPoint <= pVirDumpEnd; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
        }
        else
        {
            pVirDumpEnd = pVirStart + (cmdNum * 8 - (pVirEnd - pVirRunPos + 8)) - 8;
            for (pCmdPoint = (u16 *)pVirRunPos; (void *)pCmdPoint <= pVirEnd; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
            for (pCmdPoint = (u16 *)pVirStart; (void *)pCmdPoint <= pVirDumpEnd; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
        }
    }
    else if (mode == 2)
    {
        if (pVirWp >= pVirRunPos)
        {
            for (pCmdPoint = (u16 *)pVirRunPos; (void *)pCmdPoint <= pVirWp; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
        }
        else
        {
            for (pCmdPoint = (u16 *)pVirRunPos; (void *)pCmdPoint <= pVirEnd; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
            for (pCmdPoint = (u16 *)pVirStart; (void *)pCmdPoint <= pVirWp; pCmdPoint += 4)
            {
                seq_printf(m, "\t \033[35m [0x%08lx]: %04x, %04x, %04x, %04x \033[m\n", (unsigned long)pCmdPoint, pCmdPoint[3],
                           pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);
                _CmdqStatParseCmd(m, pCmdPoint);
            }
        }
    }
    return 0;
}

static int _CmdqRunPosProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqRunPosProcShow, NULL);
}

static ssize_t _CmdqRunPosProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[32] = {0};
    size_t len = min(sizeof(buf) - 1, count);
    int para_num;
    int i;
    unsigned long val_para[3] = {0};

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    para_num = sscanf(buf, "%li%li%li", &val_para[0], &val_para[1], &val_para[2]);
    if (para_num == 0)
    {
        CamOsPrintf("[CMDQ PROC] Try to use -> echo [channel][mode][cmd_num] > /proc/cmdq/runpos \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", CMDQ_PROC_NUMBER_MAX - 1);
        CamOsPrintf("[CMDQ PROC] mode:      0 ~ 2 \n");
        CamOsPrintf("[CMDQ PROC] cmd_num:   for mode 0, mode 1 \n");
        CamOsPrintf("[CMDQ PROC] mode 0:    CMD Before Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 1:    CMD After Running Pointer \n");
        CamOsPrintf("[CMDQ PROC] mode 2:    Running Pointer - Write Pointer\n");
    }
    else if (para_num > 3)
    {
        CamOsPrintf(
            "[CMDQ PROC] Too many parameter ! Try to use -> echo [channel][mode][cmd_num] > /proc/cmdq/runpos \n");
    }
    else
    {
        for (i = 0; i < para_num; i++)
        {
            if (i == 0)
            {
                g_cmdqPara[0] = val_para[0];
                if (val_para[0] >= CMDQ_PROC_NUMBER_MAX)
                {
                    g_cmdqPara[0] = 0;
                    CamOsPrintf("[CMDQ PROC] CMDQ channel is invalid %lu, Set to 0 \n", val_para[0]);
                }
            }
            else if (i == 1)
            {
                g_cmdqPara[1] = val_para[1];
            }
            else
            {
                g_cmdqPara[2] = val_para[2];
            }
        }
    }
    return strnlen(buf, len);
}

static const struct proc_ops g_cmdqRunPosProcOps = {
    .proc_open = _CmdqRunPosProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqRunPosProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int _CmdqTimeoutProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 ch;
    u32 uTimeNs;
    u32 uRegValue;
    u32 nToutAmount;
    u32 nToutBaseAmount;

    ch = g_cmdqProcTimeoutPara[0];
    if (ch >= CMDQ_PROC_NUMBER_MAX)
    {
        seq_printf(m, "[CMDQ PROC] CMDQ channel is invalid %u\n", ch);
        return 0;
    }
    pPrivData = &g_drvCmdPriv[ch];
    if (!pPrivData->bUsed)
    {
        seq_printf(m, "[CMDQ PROC] CMDQ channel %u is not yet used.\n", ch);
    }
    uRegValue = CmdqProcReg32R(&g_cmdqCtrl[pPrivData->nCmdqDrvIpId]->cmdqToutBaseAmount);
    nToutAmount = uRegValue & 0xFFFFF;
    nToutBaseAmount = uRegValue >> 24;
    uTimeNs = (u64)nToutAmount * nToutBaseAmount * 4000 / CMDQ_PROC_MCU_CLK;
    seq_printf(m, "[CMDQ PROC] CMDQ channel %u Timeout is: %lu ns \n", ch, (unsigned long)uTimeNs);
    return 0;
}

static int _CmdqTimeoutProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, _CmdqTimeoutProcShow, NULL);
}

static ssize_t _CmdqTimeoutProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[32] = {0};
    size_t len = min(sizeof(buf) - 1, count);
    CmdqInterfacePriv_t *pPrivData;
    unsigned long val_para[2] = {0};
    int para_num;
    u32 ch;
    u32 uTimeNs;

    if (copy_from_user(buf, buffer, len))
    {
        return count;
    }
    buf[len] = 0;

    para_num = sscanf(buf, "%li%li", &val_para[0], &val_para[1]);
    CamOsPrintf("\n");
    if (para_num != 1 && para_num != 2)
    {
        CamOsPrintf("[CMDQ PROC] echo [channel][timeout] > /proc/cmdq/timeout \n");
        CamOsPrintf("[CMDQ PROC] channel:   0 ~ %d \n", CMDQ_PROC_NUMBER_MAX - 1);
        CamOsPrintf("[CMDQ PROC] timeout:   Unit: ns, Max: 2.475 secs \n");
        return strnlen(buf, len);
    }

    ch = val_para[0];
    if (ch >= CMDQ_PROC_NUMBER_MAX)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is invalid !\n", (unsigned long)ch);
        return strnlen(buf, len);
    }
    CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is selected.\n", (unsigned long)ch);
    g_cmdqProcTimeoutPara[0] = val_para[0];
    pPrivData = &g_drvCmdPriv[ch];
    if (!pPrivData->bUsed)
    {
        CamOsPrintf("[CMDQ PROC] CMDQ channel %lu is not yet used.\n", (unsigned long)ch);
    }
    if (para_num == 2)
    {
        uTimeNs = val_para[1];
        if (MDrvCmdqSetTimeout(pPrivData, uTimeNs) < 0)
        {
            CamOsPrintf("[CMDQ PROC] CMDQ channel %lu set timeout %lu failed !\n", (unsigned long)ch,
                        (unsigned long)uTimeNs);
        }
        else
        {
            CamOsPrintf("[CMDQ PROC] Set timeout: %lu \n", (unsigned long)uTimeNs);
        }
    }
    return strnlen(buf, len);
}

static const struct proc_ops g_CmdqTimeoutProcOps = {
    .proc_open = _CmdqTimeoutProcOpen,
    .proc_read = seq_read,
    .proc_write = _CmdqTimeoutProcWrite,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

void CmdqProcInit(void)
{
    struct proc_dir_entry *pde;

    if (g_initCmdqProc)
    {
        return;
    }
    CamOsPrintf("%s %d\n", __FUNCTION__, 1281);
    g_initCmdqProc = 1;
    g_pRootCmdqDir = proc_mkdir("cmdq", NULL);
    if (!g_pRootCmdqDir)
    {
        CamOsPrintf("[CMDQ]can not create proc\n");
        return;
    }
    pde = proc_create("dbglvl", 0444, g_pRootCmdqDir, &g_cmdqDbglvlProcOps);
    if (!pde)
    {
        goto dbglvl_fail;
    }
    pde = proc_create("engdump", 0444, g_pRootCmdqDir, &g_cmdqDumpCtxProcOps);
    if (!pde)
    {
        goto engdump_fail;
    }
    pde = proc_create("finalcmd", 0444, g_pRootCmdqDir, &g_cmdqDumpFinalCmdProcOps);
    if (!pde)
    {
        goto finalcmd_fail;
    }
    pde = proc_create("dumpcmd", 0444, g_pRootCmdqDir, &g_cmdqDumpAllCmdProcOps);
    if (!pde)
    {
        goto dumpcmd_fail;
    }
    pde = proc_create("irqevt", 0444, g_pRootCmdqDir, &g_cmdqIrqEvtProcOps);
    if (!pde)
    {
        goto irqevt_fail;
    }
    pde = proc_create("stat", 0444, g_pRootCmdqDir, &g_cmdqStatProcOps);
    if (!pde)
    {
        goto stat_fail;
    }
    pde = proc_create("dumpall", 0444, g_pRootCmdqDir, &g_cmdqDumpAllBufProcOps);
    if (!pde)
    {
        goto dumpall_fail;
    }
    pde = proc_create("runpos", 0444, g_pRootCmdqDir, &g_cmdqRunPosProcOps);
    if (!pde)
    {
        goto runpos_fail;
    }
    pde = proc_create("timeout", 0444, g_pRootCmdqDir, &g_CmdqTimeoutProcOps);
    if (!pde)
    {
        goto timeout_fail;
    }
    return;

timeout_fail:
    remove_proc_entry("timeout", g_pRootCmdqDir);
runpos_fail:
    remove_proc_entry("runpos", g_pRootCmdqDir);
dumpall_fail:
    remove_proc_entry("dumpall", g_pRootCmdqDir);
stat_fail:
    remove_proc_entry("stat", g_pRootCmdqDir);
irqevt_fail:
    remove_proc_entry("irqevt", g_pRootCmdqDir);
dumpcmd_fail:
    remove_proc_entry("dumpcmd", g_pRootCmdqDir);
finalcmd_fail:
    remove_proc_entry("finalcmd", g_pRootCmdqDir);
engdump_fail:
    remove_proc_entry("engdump", g_pRootCmdqDir);
dbglvl_fail:
    return;
}

void CmdqProcDeInit(void)
{
    if (!g_initCmdqProc)
    {
        return;
    }
    g_initCmdqProc = 0;
    CamOsPrintf("%s %d\n", __FUNCTION__, 1365);
    remove_proc_entry("dbglvl", g_pRootCmdqDir);
    remove_proc_entry("engdump", g_pRootCmdqDir);
    remove_proc_entry("finalcmd", g_pRootCmdqDir);
    remove_proc_entry("dumpcmd", g_pRootCmdqDir);
    remove_proc_entry("irqevt", g_pRootCmdqDir);
    remove_proc_entry("stat", g_pRootCmdqDir);
    remove_proc_entry("dumpall", g_pRootCmdqDir);
    remove_proc_entry("runpos", g_pRootCmdqDir);
    remove_proc_entry("timeout", g_pRootCmdqDir);
    remove_proc_entry("cmdq", NULL);
}
