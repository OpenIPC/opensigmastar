#include "cam_os_wrapper.h"
#include "../../inc/drv_cmdq.h"
#include "../../../hal/mercury6/inc/hal_cmdq_dbg.h"
#include "../../../hal/mercury6/inc/hal_cmdq_reg.h"
#include "../../inc/drvcmdq_stat.h"
#include "../../../hal/mercury6/inc/hal_cmdq.h"
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

#define CMDQ_PROC_NUMBER_MAX    8
#define CMDQ_PROC_DUMP_ALL      8
#define CMDQ_PROC_DUMP_ALL_SIZE 0x100000

#define CMDQ_PROC_CMD_NULL      0x00
#define CMDQ_PROC_CMD_WRITE     0x10
#define CMDQ_PROC_CMD_WAIT      0x20
#define CMDQ_PROC_CMD_POLLEQ    0x30
#define CMDQ_PROC_CMD_POLLNEQ   0xB0

extern CmdqInterfacePriv_t gDrvCmdPriv[CMDQ_PROC_NUMBER_MAX];
extern DrvCmdqStatInfo_t gDrvCmdqStatInfo[CMDQ_PROC_NUMBER_MAX];
extern char gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_MAX][10];
extern REG_CMDQCtrl *_CMDQCtrl[CMDQ_PROC_NUMBER_MAX];

u32 _MDrvCmdqTransPhyBuf2VirBuf(CmdqInterfacePriv_t *pPrivData, u32 PhyBufAddr);

inline u32 CmdqProcReg32R(REG32 *reg);
static int CmdqDbglvlProcShow(struct seq_file *m, void *v);
static int CmdqDbglvlProcOpen(struct inode *inode, struct file *file);
static ssize_t CmdqDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static inline void CmdqDumpHalRegProcShow(struct seq_file *m, void *v, u32 eIpNum);
static int CmdqDumpCtxProcShow(struct seq_file *m, void *v);
static int CmdqDumpCtxProcOpen(struct inode *inode, struct file *file);
static int CmdqDumpFinalCmdProcShow(struct seq_file *m, void *v);
static int CmdqDumpFinalCmdProcOpen(struct inode *inode, struct file *file);
static int CmdqDumpAllCmdProcShow(struct seq_file *m, void *v);
static int CmdqDumpAllBufProcShow(struct seq_file *m, void *v);
static int CmdqDumpAllCmdProcOpen(struct inode *inode, struct file *file);
static int CmdqDumpAllBufProcOpen(struct inode *inode, struct file *file);
static ssize_t CmdqDumpAllProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static ssize_t CmdqDumpAllBufProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int CmdqIrqEvtProcShow(struct seq_file *m, void *v);
static int CmdqIrqEvtProcOpen(struct inode *inode, struct file *file);
static ssize_t CmdqIrqEvtProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static inline void _CmdqStatParseCmd(struct seq_file *m, u16 *pCmdPoint);
static void _CmdqDumpCommand(CmdqInterfacePriv_t *pPrivData, struct seq_file *m, u32 pPhyStart, u32 pPhyEnd);
static int CmdqStatProcShow(struct seq_file *m, void *v);
static int CmdqStatProcOpen(struct inode *inode, struct file *file);
static ssize_t CmdqStatProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
void CmdqProcInit(void);
void CmdqProcDeInit(void);

u32 gInitCmdqProc = 0;
u32 gCmdqDumEngine = 0;

struct proc_dir_entry *gpRootCmdqDir;

inline u32 CmdqProcReg32R(REG32 *reg)
{
    u32 value;

    value = (reg)->H << 16;
    value |= (reg)->L;

    return value;
}

static int CmdqDbglvlProcShow(struct seq_file *m, void *v)
{
    seq_printf(m, "0:disbale 1: lv1 2:lv2 4:lv3 7:all\n");
    seq_printf(m, "dbglvl = 0x%08x\n", gCmdqDbgLvl);
    return 0;
}

static int CmdqDbglvlProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqDbglvlProcShow, NULL);
}

static ssize_t CmdqDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
        printk(": %s is not in hex or decimal form.\n", buf);
    else
        gCmdqDbgLvl = val;

    return strnlen(buf, len);
}

static const struct file_operations CmdqDbglvlProcOps =
{
    .open = CmdqDbglvlProcOpen,
    .read = seq_read,
    .write = CmdqDbglvlProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static inline void CmdqDumpHalRegProcShow(struct seq_file *m, void *v, u32 eIpNum)
{
    seq_printf(m, "*************************************************************\n");

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Enable, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Enable));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Mode));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_St_Ptr));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_End_Ptr));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Wr_Mi_Wadr));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Rd_Mi_Radr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Rd_Mi_Radr));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Buf_Radr_Wadr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Buf_Radr_Wadr));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_0F_0E, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_0F_0E));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Length_ReadMode));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Mask_Setting, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Mask_Setting));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Wait_Trig));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Force_Skip, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Force_Skip));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Tout_Base_Amount, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Tout_Base_Amount));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Mode_Enable));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_One_Step_Trig));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Replace_Dat2_3, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Replace_Dat2_3));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_En_Clk_Miu));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Debug_Sel, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Debug_Sel));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Dma_State_Rb_Cmd, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Dma_State_Rb_Cmd));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Sel_Decode_State, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Sel_Decode_State));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Raw_Irq_Final_Irq));

    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Irq_Mask_Irq_Force));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Sw_Trig_Cap_Sel_Irq_Clr));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Poll_Ratio_Wait_Time));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Ptr_Vld, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Cmd_Ptr_Vld));

    seq_printf(m, "tb irq clr = 0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Trig_Bus_Irq_Clr, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Trig_Bus_Irq_Clr));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_Hw_dummy, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_Hw_dummy));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_dummy, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_dummy));
    seq_printf(m, "0x%08x-0x%08x\n", (u32)&_CMDQCtrl[eIpNum]->CMDQ_dummy, CmdqProcReg32R(&_CMDQCtrl[eIpNum]->CMDQ_dummy));
}

static int CmdqDumpCtxProcShow(struct seq_file *m, void *v)
{
    int i, j;
    u32 s, e, r, w;

    seq_printf(m, "-- Total %d CMDQ HW Ver:%s---------------------------------------------\n", CMDQ_PROC_NUMBER_MAX, "V1.4");
    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        if (gDrvCmdPriv[i].bUsed)
        {
            seq_printf(m, " ====================================================== CMDQ #%d ===============\n", i);
            seq_printf(m, " Mode: (%d-%d-%d)DRVID(%d-%d)\n", gDrvCmdPriv[i].nCmdMode, gDrvCmdPriv[i].bForceRIU,
                       gDrvCmdPriv[i].bUsed, gDrvCmdPriv[i].CmdqIpId, gDrvCmdPriv[i].nCmdqDrvIpId);

            seq_printf(m, " Basis: miu        size         phyadr -     viradr \n");
            seq_printf(m, "        0x%8x      0x%8x        0x%08X - 0x%08X \n", gDrvCmdPriv[i].nCmdqRiuBase,
                       gDrvCmdPriv[i].tCmdqBuf.nBufSize, gDrvCmdPriv[i].tCmdqBuf.BufPhy, gDrvCmdPriv[i].tCmdqBuf.BufVir);

            s = (u32)gDrvCmdPriv[i].tCmdqInfo.pBufStart;
            e = (u32)gDrvCmdPriv[i].tCmdqInfo.pBufEnd;
            w = (u32)gDrvCmdPriv[i].tCmdqInfo.pBufWrite;
            r = HAL_CMDQ_Read_Pointer(i) << 4;
            seq_printf(m, "s,e,w,r: 0x%08x, 0x%08x, 0x%08x, 0x%08x\n", s, e, w, r);
            seq_printf(m, "fire_w,total_cnt,current_cnt: 0x%08x,%d,%d\n", (u32)gDrvCmdPriv[i].tCmdqInfo.pBufFireWriteHw,
                       gDrvCmdPriv[i].tCmdqInfo.nTotalCmdCount, gDrvCmdPriv[i].tCmdqInfo.nCurCmdCount);

            CmdqDumpHalRegProcShow(m, v, i);

            seq_printf(m, "-- CMDQ forbidden tag ----------------------------------------------------------\n");

            for (j = 0; j < 128; j++)
            {
                if (gDrvCmdPriv[i].nForbiddenTag[j] == 0)
                    break;

                if ((j % 16) == 0)
                {
                    seq_printf(m, "forbidden tag=0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x-0x%x\n",
                               gDrvCmdPriv[i].nForbiddenTag[j], gDrvCmdPriv[i].nForbiddenTag[j + 1],
                               gDrvCmdPriv[i].nForbiddenTag[j + 2], gDrvCmdPriv[i].nForbiddenTag[j + 3],
                               gDrvCmdPriv[i].nForbiddenTag[j + 4], gDrvCmdPriv[i].nForbiddenTag[j + 5],
                               gDrvCmdPriv[i].nForbiddenTag[j + 6], gDrvCmdPriv[i].nForbiddenTag[j + 7],
                               gDrvCmdPriv[i].nForbiddenTag[j + 8], gDrvCmdPriv[i].nForbiddenTag[j + 9],
                               gDrvCmdPriv[i].nForbiddenTag[j + 10], gDrvCmdPriv[i].nForbiddenTag[j + 11],
                               gDrvCmdPriv[i].nForbiddenTag[j + 12], gDrvCmdPriv[i].nForbiddenTag[j + 13],
                               gDrvCmdPriv[i].nForbiddenTag[j + 14], gDrvCmdPriv[i].nForbiddenTag[j + 15]);
                }
            }
        }
    }

    seq_printf(m, "-- CMDQ Dump Context ----------------------------------------------------------\n");

    return 0;
}

static int CmdqDumpCtxProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqDumpCtxProcShow, NULL);
}

static const struct file_operations CmdqDumpCtxProcOps =
{
    .open = CmdqDumpCtxProcOpen,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int CmdqDumpFinalCmdProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 Command_15_0_bit, Command_31_16_bit, Command_55_32_bit, Command_63_56_bit;
    u32 i;

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &gDrvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            Command_15_0_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x00000);
            Command_31_16_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x10000);
            Command_55_32_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x20000);
            Command_63_56_bit = HAL_CMDQ_Error_Command(pPrivData->nCmdqDrvIpId, 0x30000);

            MDrvCmdqAnalysisCrashCommand(Command_63_56_bit, Command_55_32_bit, Command_31_16_bit, Command_15_0_bit, 1);
        }
    }

    return 0;
}

static int CmdqDumpFinalCmdProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqDumpFinalCmdProcShow, NULL);
}

static const struct file_operations CmdqDumpFinalCmdProcOps =
{
    .open = CmdqDumpFinalCmdProcOpen,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int CmdqDumpAllCmdProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nCmdCnt;
    u16 *pCmdPoint;
    u16 *pVirLastBufwrite;
    u16 *pVirStartBufwrite;
    u16 *pVirEndBufwrite;
    u16 *pVirBufwrite;

    if (gCmdqDumEngine == CMDQ_PROC_DUMP_ALL)
    {
        nCmdCnt = 0;
        pCmdPoint = (u16 *)gDrvCmdPriv[0].tCmdqBuf.BufVir;
        seq_printf(m, "[CMDQ_all]\033[35mpCmdPoint: %08x, size: %08x \033[m\n", gDrvCmdPriv[0].tCmdqBuf.BufVir, CMDQ_PROC_DUMP_ALL_SIZE);

        for (; pCmdPoint < (u16 *)(gDrvCmdPriv[0].tCmdqBuf.BufVir + CMDQ_PROC_DUMP_ALL_SIZE); pCmdPoint += 4)
        {
            seq_printf(m, "[CMDQ_all]\033[35mCommand[%d]: %04x, %04x, %04x, %04x \033[m\n", nCmdCnt, pCmdPoint[0],
                       pCmdPoint[1], pCmdPoint[2], pCmdPoint[3]);
            nCmdCnt++;
        }

        return 0;
    }

    if (gCmdqDumEngine > CMDQ_PROC_DUMP_ALL)
    {
        printk("[CMDQ]CMDQ num is ill(%d)\n", gCmdqDumEngine);
        return 0;
    }

    pPrivData = &gDrvCmdPriv[gCmdqDumEngine];

    if (!pPrivData->bUsed)
        return 0;

    pVirStartBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufStart);

    pVirLastBufwrite = pVirStartBufwrite;
    if (pPrivData->tCmdqInfo.pBufLastFireWriteHw)
        pVirLastBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufLastFireWriteHw << 4);

    pVirEndBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufEnd);

    if (pPrivData->tCmdqInfo.pBufFireWriteHw)
    {
        pVirBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufFireWriteHw << 4);
    }
    else
    {
        printk("[CMDQ]CMDQ(%d) no fire yet\n", gCmdqDumEngine);
        return 0;
    }

    if (pVirLastBufwrite < pVirBufwrite)
    {
        for (pCmdPoint = pVirLastBufwrite; pCmdPoint < pVirBufwrite; pCmdPoint += 4)
        {
            MDrvCmdqAnalysisCrashCommand(pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], 1);
        }
    }
    else if (pVirLastBufwrite > pVirBufwrite)
    {
        for (pCmdPoint = pVirLastBufwrite; pCmdPoint < pVirEndBufwrite; pCmdPoint += 4)
        {
            MDrvCmdqAnalysisCrashCommand(pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], 1);
        }

        for (pCmdPoint = pVirStartBufwrite; pCmdPoint < pVirBufwrite; pCmdPoint += 4)
        {
            MDrvCmdqAnalysisCrashCommand(pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], 1);
        }
    }

    return 0;
}

static int CmdqDumpAllBufProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 nCmdCnt;
    u16 *pCmdPoint;
    u16 *pVirStartBufwrite;
    u16 *pVirEndBufwrite;

    if (gCmdqDumEngine == CMDQ_PROC_DUMP_ALL)
    {
        nCmdCnt = 0;
        pCmdPoint = (u16 *)gDrvCmdPriv[0].tCmdqBuf.BufVir;
        seq_printf(m, "[CMDQ_all]\033[35mpCmdPoint: %08x, size: %08x \033[m\n", gDrvCmdPriv[0].tCmdqBuf.BufVir, CMDQ_PROC_DUMP_ALL_SIZE);

        for (; pCmdPoint < (u16 *)(gDrvCmdPriv[0].tCmdqBuf.BufVir + CMDQ_PROC_DUMP_ALL_SIZE); pCmdPoint += 4)
        {
            seq_printf(m, "[CMDQ_all]\033[35mCommand[%d]: %04x, %04x, %04x, %04x \033[m\n", nCmdCnt, pCmdPoint[0],
                       pCmdPoint[1], pCmdPoint[2], pCmdPoint[3]);
            nCmdCnt++;
        }

        return 0;
    }

    if (gCmdqDumEngine > CMDQ_PROC_DUMP_ALL)
    {
        printk("[CMDQ]CMDQ num is ill(%d)\n", gCmdqDumEngine);
        return 0;
    }

    pPrivData = &gDrvCmdPriv[gCmdqDumEngine];

    if (!pPrivData->bUsed)
        return 0;

    pVirStartBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufStart);
    pVirEndBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, (u32)pPrivData->tCmdqInfo.pBufEnd);

    printk("[CMDQ(%d)]show all-area,[pVirStartBufwrite=(0x%x)] [pVirEndBufwrite=(0x%x)] \n", gCmdqDumEngine,
           (u32)pVirStartBufwrite, (u32)pVirEndBufwrite);

    for (pCmdPoint = pVirStartBufwrite; pCmdPoint < pVirEndBufwrite; pCmdPoint += 4)
    {
        MDrvCmdqAnalysisCrashCommand(pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0], 1);
    }

    return 0;
}

static int CmdqDumpAllCmdProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqDumpAllCmdProcShow, NULL);
}

static int CmdqDumpAllBufProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqDumpAllBufProcShow, NULL);
}

static ssize_t CmdqDumpAllProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%li", &val) != 1)
    {
        printk(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        if (val == 100)
        {
            gCmdqDumEngine = CMDQ_PROC_DUMP_ALL;
        }
        else if (val >= CMDQ_PROC_NUMBER_MAX)
        {
            printk("[CMDQ]CMDQ num is ill(%lu)\n", val);
        }
        else
        {
            gCmdqDumEngine = val;
        }
    }

    return strnlen(buf, len);
}

static ssize_t CmdqDumpAllBufProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned long val;

    if (copy_from_user(buf, buffer, len))
        return count;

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
            gCmdqDumEngine = CMDQ_PROC_DUMP_ALL;
        }
        else if (val >= CMDQ_PROC_NUMBER_MAX)
        {
            printk("[CMDQ]CMDQ num is ill(%lu)\n", val);
        }
        else
        {
            gCmdqDumEngine = val;
        }
    }

    return strnlen(buf, len);
}

static const struct file_operations CmdqDumpAllCmdProcOps =
{
    .open = CmdqDumpAllCmdProcOpen,
    .read = seq_read,
    .write = CmdqDumpAllProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static const struct file_operations CmdqDumpAllBufProcOps =
{
    .open = CmdqDumpAllBufProcOpen,
    .read = seq_read,
    .write = CmdqDumpAllBufProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static int CmdqIrqEvtProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 i;
    u16 nIrqMsk;

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &gDrvCmdPriv[i];
        if (pPrivData->bUsed)
        {
            nIrqMsk = HAL_CMDQ_GetISRMSK(pPrivData->nCmdqDrvIpId);
            seq_printf(m, "[CMDQ_%d] IrqMask: %04x\n", i, nIrqMsk);
        }
    }

    seq_printf(m, "[CMDQ_%d] echo cmdqId Mask (0x1:poll neq 0x2:poll eq 0x4:wait 0x8:write)\n", gCmdqDumEngine);

    return 0;
}

static int CmdqIrqEvtProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqIrqEvtProcShow, NULL);
}

static ssize_t CmdqIrqEvtProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned int val;
    CmdqInterfacePriv_t *pPrivData;
    u32 i;
    u32 nIrqMsk;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%x", &val) != 1)
    {
        printk(": %s is not in hex or decimal form.\n", buf);
    }
    else
    {
        for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
        {
            pPrivData = &gDrvCmdPriv[i];
            if (pPrivData->bUsed)
            {
                nIrqMsk = HAL_CMDQ_GetISRMSK(pPrivData->nCmdqDrvIpId);

                if (val & 0x1)
                    nIrqMsk |= 0x100;
                else
                    nIrqMsk &= ~0x100;

                if (val & 0x2)
                    nIrqMsk |= 0x200;
                else
                    nIrqMsk &= ~0x200;

                if (val & 0x4)
                    nIrqMsk |= 0x400;
                else
                    nIrqMsk &= ~0x400;

                if (val & 0x8)
                    nIrqMsk |= 0x1000;
                else
                    nIrqMsk &= ~0x1000;

                HAL_CMDQ_SetISRMSK(pPrivData->nCmdqDrvIpId, nIrqMsk);
            }
        }
    }

    return strnlen(buf, len);
}

static const struct file_operations CmdqIrqEvtProcOps =
{
    .open = CmdqIrqEvtProcOpen,
    .read = seq_read,
    .write = CmdqIrqEvtProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

static inline void _CmdqStatParseCmd(struct seq_file *m, u16 *pCmdPoint)
{
    u8 cmd = pCmdPoint[3] >> 8;

    switch (cmd)
    {
        case CMDQ_PROC_CMD_NULL:
            seq_printf(m, "\t\033[32m        %10s\033[m\n", gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_NULL]);
            break;
        case CMDQ_PROC_CMD_WRITE:
            seq_printf(m, "\t\033[32m        %10s - Bank 0x%04x Offset 0x%02x = 0x%04x & ~(0x%04x) \033[m\n",
                       gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_WRITE],
                       ((((pCmdPoint[3] & 0xFF) << 16) + pCmdPoint[2]) >> 7),
                       (pCmdPoint[2] & 0x7F), pCmdPoint[1], pCmdPoint[0]);
            break;
        case CMDQ_PROC_CMD_WAIT:
            seq_printf(m, "\t\033[32m        %10s - Trigger Bus 0x%04x\033[m\n", gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_WAIT],
                       pCmdPoint[0]);
            break;
        case CMDQ_PROC_CMD_POLLEQ:
            seq_printf(m, "\t\033[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \033[m\n",
                       gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_POLLEQ],
                       ((((pCmdPoint[3] & 0xFF) << 16) + pCmdPoint[2]) >> 7),
                       (pCmdPoint[2] & 0x7F), pCmdPoint[1], pCmdPoint[0]);
            break;
        case CMDQ_PROC_CMD_POLLNEQ:
            seq_printf(m, "\t\033[32m        %10s - Bank 0x%04x Offset 0x%02x == 0x%04x & ~(0x%04x) \033[m\n",
                       gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_POLLNEQ],
                       ((((pCmdPoint[3] & 0xFF) << 16) + pCmdPoint[2]) >> 7),
                       (pCmdPoint[2] & 0x7F), pCmdPoint[1], pCmdPoint[0]);
            break;
        default:
            seq_printf(m, "\t\033[32m        %10s\033[m\n", gDrvCmdqCmdStr[DRVCMDQSTAT_CMDTYPE_INVALID]);
            break;
    }
}

static void _CmdqDumpCommand(CmdqInterfacePriv_t *pPrivData, struct seq_file *m, u32 pPhyStart, u32 pPhyEnd)
{
    u16 *pCmdPoint;
    u16 *pVirStartBufwrite;
    u16 *pVirEndBufwrite;

    pVirStartBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPhyStart);
    pVirEndBufwrite = (u16 *)_MDrvCmdqTransPhyBuf2VirBuf(pPrivData, pPhyEnd);
    for (pCmdPoint = pVirStartBufwrite; pCmdPoint < pVirEndBufwrite; pCmdPoint += 4)
    {
        seq_printf(m, "\t[CMDQ_%d]\033[35mCommand[0x%08x]: %04x, %04x, %04x, %04x \033[m\n", gCmdqDumEngine, (u32)pCmdPoint,
                   pCmdPoint[3], pCmdPoint[2], pCmdPoint[1], pCmdPoint[0]);

        _CmdqStatParseCmd(m, pCmdPoint);
    }
}

static int CmdqStatProcShow(struct seq_file *m, void *v)
{
    CmdqInterfacePriv_t *pPrivData;
    u32 i, j;
    u32 idxBufLast;
    u32 s, e, r, w;
    u32 pointer_fifo;
    u32 nBufDepth;
    u32 BufWritePrev;
    u32 nCmdCntAccumulate = 0;
    bool bBufOverwrite;

    for (i = 0; i < CMDQ_PROC_NUMBER_MAX; i++)
    {
        pPrivData = &gDrvCmdPriv[i];

        if (!pPrivData->bUsed)
            continue;

        seq_printf(m, "[CMDQ_%d]\n", i);

        if (gDrvCmdqStatInfo[i].stKickHist.nCurrIdx == 0)
            idxBufLast = gDrvCmdqStatInfo[i].stKickHist.nMaxHistCount - 1;
        else
            idxBufLast = gDrvCmdqStatInfo[i].stKickHist.nCurrIdx - 1;

        seq_printf(m, "  Kick History: (curr-max):(%d-%d)\n", gDrvCmdqStatInfo[i].stKickHist.nCurrIdx,
                   gDrvCmdqStatInfo[i].stKickHist.nMaxHistCount);

        s = (u32)pPrivData->tCmdqInfo.pBufStart;
        e = (u32)pPrivData->tCmdqInfo.pBufEnd;
        w = (u32)pPrivData->tCmdqInfo.pBufWrite;
        r = HAL_CMDQ_Read_Pointer(i) << 4;
        nBufDepth = (e - s) >> 3;
        pointer_fifo = HAL_CMDQ_Buff_Read_Pointer(i);
        seq_printf(m, "    - buffer depth: %d cmds\n", nBufDepth);
        seq_printf(m, "    - s,e,w,r: 0x%08x, 0x%08x, 0x%08x, 0x%08x\n", s, e, w, r);
        seq_printf(m, "    - sram w,r: %03d, %03d\n", pointer_fifo & 0x7F, (pointer_fifo >> 16) & 0x7);

        bBufOverwrite = 0;
        j = idxBufLast;
        do
        {
            seq_printf(m, "    [%d]: 0x%08x -> %6d cmds @ %u.%u\n", j, gDrvCmdqStatInfo[i].stKickHist.BufLastFireWrite[j],
                       gDrvCmdqStatInfo[i].stKickHist.BufLastFireCount[j],
                       gDrvCmdqStatInfo[i].stKickHist.stTimeStampFire[j].nSec,
                       gDrvCmdqStatInfo[i].stKickHist.stTimeStampFire[j].nNanoSec);

            if (gDrvCmdqStatInfo[i].stKickHist.BufLastFireCount[j])
            {
                if ((nCmdCntAccumulate + gDrvCmdqStatInfo[i].stKickHist.BufLastFireCount[j] > nBufDepth) || bBufOverwrite)
                {
                    seq_printf(m, "\t\033[35m - Buffer has been overwritten - \033[m\n");
                    bBufOverwrite = 1;
                }
                else
                {
                    BufWritePrev = gDrvCmdqStatInfo[i].stKickHist.BufLastFireWrite[j]
                                   - gDrvCmdqStatInfo[i].stKickHist.BufLastFireCount[j] * 8;

                    if (BufWritePrev < s)
                    {
                        _CmdqDumpCommand(pPrivData, m, e - (s - BufWritePrev), e);
                        BufWritePrev = s;
                    }

                    _CmdqDumpCommand(pPrivData, m, BufWritePrev, gDrvCmdqStatInfo[i].stKickHist.BufLastFireWrite[j]);

                    nCmdCntAccumulate += gDrvCmdqStatInfo[i].stKickHist.BufLastFireCount[j];
                }
            }

            if (j == 0)
                j = gDrvCmdqStatInfo[i].stKickHist.nMaxHistCount;
            j--;
        } while (j != idxBufLast);

        seq_printf(m, "  CMD statistics:\n");
        for (j = 0; j < DRVCMDQSTAT_CMDTYPE_MAX; j++)
        {
            seq_printf(m, "    %10s: %6d\n", gDrvCmdqCmdStr[j], gDrvCmdqStatInfo[i].stCmdCount.nCmdCount[j]);
        }
    }

    return 0;
}

static int CmdqStatProcOpen(struct inode *inode, struct file *file)
{
    return single_open(file, CmdqStatProcShow, NULL);
}

static ssize_t CmdqStatProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    char buf[] = "0x00000000\n";
    size_t len = min(sizeof(buf) - 1, count);
    unsigned int eng;
    CmdqInterfacePriv_t *pPrivData;

    if (copy_from_user(buf, buffer, len))
        return count;

    buf[len] = 0;
    if (sscanf(buf, "%x", &eng) == 1)
    {
        pPrivData = &gDrvCmdPriv[eng];
        if (!pPrivData->bUsed)
            return count;

        CamOsPrintf("[CMDQ_%d] Reset cmdq statistics.\n", pPrivData->nCmdqDrvIpId);
        DrvCmdqStatClear(pPrivData->nCmdqDrvIpId);
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", buf);
    }

    return strnlen(buf, len);
}

static const struct file_operations CmdqStatProcOps =
{
    .open = CmdqStatProcOpen,
    .read = seq_read,
    .write = CmdqStatProcWrite,
    .llseek = seq_lseek,
    .release = single_release,
};

void CmdqProcInit(void)
{
    struct proc_dir_entry *pde;

    if (gInitCmdqProc)
        return;

    CamOsPrintf("%s %d\n", __FUNCTION__, 822);
    gInitCmdqProc = 1;

    gpRootCmdqDir = proc_mkdir("cmdq", NULL);
    if (!gpRootCmdqDir)
    {
        CamOsPrintf("[CMDQ]can not create proc\n");
        return;
    }

    pde = proc_create("dbglvl", S_IRUGO, gpRootCmdqDir, &CmdqDbglvlProcOps);
    if (!pde)
        goto out_dbglvl;

    pde = proc_create("engdump", S_IRUGO, gpRootCmdqDir, &CmdqDumpCtxProcOps);
    if (!pde)
        goto out_engdump;

    pde = proc_create("finalcmd", S_IRUGO, gpRootCmdqDir, &CmdqDumpFinalCmdProcOps);
    if (!pde)
        goto out_finalcmd;

    pde = proc_create("dumpcmd", S_IRUGO, gpRootCmdqDir, &CmdqDumpAllCmdProcOps);
    if (!pde)
        goto out_dumpcmd;

    pde = proc_create("irqevt", S_IRUGO, gpRootCmdqDir, &CmdqIrqEvtProcOps);
    if (!pde)
        goto out_irqevt;

    pde = proc_create("stat", S_IRUGO, gpRootCmdqDir, &CmdqStatProcOps);
    if (!pde)
        goto out_stat;

    pde = proc_create("dumpall", S_IRUGO, gpRootCmdqDir, &CmdqDumpAllBufProcOps);
    if (!pde)
        goto out_dumpall;

    return;

out_dumpall:
    remove_proc_entry("dumpall", gpRootCmdqDir);
out_stat:
    remove_proc_entry("stat", gpRootCmdqDir);
out_irqevt:
    remove_proc_entry("irqevt", gpRootCmdqDir);
out_dumpcmd:
    remove_proc_entry("dumpcmd", gpRootCmdqDir);
out_finalcmd:
    remove_proc_entry("finalcmd", gpRootCmdqDir);
out_engdump:
    remove_proc_entry("engdump", gpRootCmdqDir);
out_dbglvl:
    return;
}

void CmdqProcDeInit(void)
{
    if (gInitCmdqProc)
    {
        gInitCmdqProc = 0;
        CamOsPrintf("%s %d\n", __FUNCTION__, 876);
        remove_proc_entry("dbglvl", gpRootCmdqDir);
        remove_proc_entry("engdump", gpRootCmdqDir);
        remove_proc_entry("finalcmd", gpRootCmdqDir);
        remove_proc_entry("dumpcmd", gpRootCmdqDir);
        remove_proc_entry("irqevt", gpRootCmdqDir);
        remove_proc_entry("stat", gpRootCmdqDir);
        remove_proc_entry("dumpall", gpRootCmdqDir);
        remove_proc_entry("cmdq", NULL);
    }
}
