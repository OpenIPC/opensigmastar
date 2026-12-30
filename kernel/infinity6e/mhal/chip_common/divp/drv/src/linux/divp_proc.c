#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_divp_datatype.h"
#include "../../inc/linux/dip_dbg.h"
#include "../../../hal/infinity6e/pub/mhal_dip.h"
#include "../../../hal/common/mhal_dip_common.h"
#include "../../inc/mdrv_divp.h"
#include "../../inc/divp_proc.h"

MS_BOOL HAL_XC_HvspSramDump(void *pstCmdQInfo, HalDipHvspSramDumpType_e endump, u32 u32Sram, HalDipHvspSramColorType_e eChromaEn);

typedef struct
{
    int argc;
    char **argv;
} DrvDivpOsStringConfig_t;

static int DivpDbglvlProcShow(struct seq_file *m, void *v);
static int DivpDbglvlProcOpen(struct inode *inode, struct file *file);
static ssize_t DivpDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static ssize_t DivpDevInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int DivpDevInfoProcShow(struct seq_file *m, void *v);
static int DivpDevInfoProcOpen(struct inode *inode, struct file *file);
static int DivpShowChanInfoProcShow(struct seq_file *m, void *v);
static int DivpShowChanInfoProcOpen(struct inode *inode, struct file *file);
static ssize_t DivpShowChanInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
static int DivpDumpFinalCmdProcShow(struct seq_file *m, void *v);
static int DivpDumpFinalCmdProcOpen(struct inode *inode, struct file *file);
static int DivpDumpHvspProcShow(struct seq_file *m, void *v);
static int DivpDumpHvspProcOpen(struct inode *inode, struct file *file);
struct file *DrvDivpFsOpenFile(char *path, int flag, int mode);
long unsigned int DrvDivpFsGetSize(struct file *fp);
int DrvDivpFsReadFile(struct file *fp, char *buf, int readlen);
int DrvDivpFsCloseFile(struct file *fp);
int DrvDivpOsStrToL(char *str, u16 u16Base, u32 *pValue);
int _DrvDivpOsSplit(char **arr, char *str, char *del);
void DrvDivpOsSplitString(char *str, DrvDivpOsStringConfig_t *pstStrCfg);
static ssize_t DivpDumpHvspProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos);
void DivpProcInit(void);
void DivpProcDeInit(void);

static u32 gInitDivpProc;

static s32 g_s32ShowChanInfoId = -1;

static MS_U8 *pvHvspFilter;

struct proc_dir_entry *gpRootDivpDir;

static int DivpDbglvlProcShow(struct seq_file *m, void *v)
{
    seq_printf(m,"0: disbale, 1: level 1, 2: level 2, 4: level 3, 7: all\n");
    seq_printf(m,"dbglvl = 0x%08x\n",gDipDbgLvl);
    return 0;
}

static int DivpDbglvlProcOpen(struct inode *inode, struct file *file)
{
	return single_open(file, DivpDbglvlProcShow, NULL);
}

static ssize_t DivpDbglvlProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    int iVar2;
    size_t p2;
    u32 local_2c;
    char buf[12];

    p2 = count;
    if (10 < count)
    {
        p2 = 0xb;
    }
    strncpy(buf,"0x00000000\n",0xc);
    if (!copy_from_user(buf, buffer, p2))
    {
        buf[p2] = 0;
        iVar2 = sscanf(buf,"%li",&local_2c);
        if (iVar2 == 1)
        {
            gDipDbgLvl = local_2c;
        }
        else
        {
            CamOsPrintf(": %s is not in hex or decimal form.\n",buf);
        }
        count = strnlen(buf,p2);
    }
    return count;
}

static const struct file_operations DivpDbglvlProcOps = {
    NULL, seq_lseek, seq_read, DivpDbglvlProcWrite, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    DivpDbglvlProcOpen, NULL, single_release,
};

static ssize_t DivpDevInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    int iVar2;
    size_t p2;
    unsigned long local_2c;
    char buf[12];

    p2 = count;
    if (10 < count)
    {
        p2 = 0xb;
    }
    strncpy(buf,"0x00000000\n",0xc);
    if (!copy_from_user(buf, buffer, p2))
    {
        buf[p2] = 0;
        iVar2 = sscanf(buf,"%li",&local_2c);
        if (iVar2 == 1)
        {
            gDipDevReport = local_2c;
            HAL_XC_DIP_InitReportSetting(NULL,g_stDipRes[0].devinfo,&g_stDipRes[0].eReport);
        }
        else
        {
            CamOsPrintf(": %s is not in hex or decimal form.\n",buf);
        }
        count = strnlen(buf,p2);
    }
    return count;
}

static int DivpDevInfoProcShow(struct seq_file *m, void *v)
{
    MS_U16 MVar1;
    MS_U16 MVar2;
    MHAL_DIVP_InstPrivate_t *pMVar3;
    MHAL_DIVP_InstPrivate_t **ppMVar4;
    char *pcVar5;
    int iVar6;
    MS_U32 MVar7;

    iVar6 = 0;
    seq_printf(m,"-- Total DIVP channel num : %d ---------------------------------------------\n", g_stDipRes[0].u8NumOpening);
    seq_printf(m," ==========================================================================\n");
    seq_printf(m,"  Channel   InW   InH   InFt InSrc OutW OutH OutFt   FrmCnt  fps time\n");
    seq_printf(m," --------------------------------------------------------------------------\n");
    ppMVar4 = g_stDipRes[0].ctx;
    do
    {
        pMVar3 = *ppMVar4;
        if (pMVar3 != NULL)
        {
            seq_printf(m,"   %2d       %4d  %4d  %2d    %2d     %4d %4d %2d    %8d  %2d  %4d\n", pMVar3->u8ChannelId,(pMVar3->stDiprInfo).u16Width,(pMVar3->stDiprInfo).u16Height, (pMVar3->stDiprInfo).enDataFmt,(pMVar3->stAttr).eInputSrc, (pMVar3->stDipwInfo).u16Width,(pMVar3->stDipwInfo).u16Height, (pMVar3->stDipwInfo).enDataFmt,(u16)pMVar3->u32CurFrameCnt,pMVar3->fps, pMVar3->time_elapsed);
        }
        iVar6 = iVar6 + 1;
        ppMVar4 = ppMVar4 + 1;
    } while (iVar6 != 0x22);
    seq_printf(m,"------------------------  Real Time Part ------------------------\n");
    seq_printf(m,"DIP Recovery Cnt@:%u\n",g_stDipRes[0].u32RecoveryCnt);
    MVar1 = HAL_XC_DIP_GetHWIdleStatus();
    pcVar5 = "Idle";
    if (MVar1 == 0)
    {
        pcVar5 = "Active";
    }
    MVar1 = HAL_XC_DIP_GetHWCh();
    MVar2 = HAL_XC_DIP_GetHWFrameCnt();
    seq_printf(m,"DIP is %s Ch:%hd FC@:%hd\n",pcVar5,MVar1,MVar2);
    MVar7 = g_stDipRes[0].stBufferInfo.stDoneInfo.u32DoneTimeStamp;
    seq_printf(m,"DIP Done Info Ch:%hd FC:%hd @:%u\n",g_stDipRes[0].stBufferInfo.stDoneInfo.u16ChanId, g_stDipRes[0].stBufferInfo.stDoneInfo.u16FrameId, g_stDipRes[0].stBufferInfo.stDoneInfo.u32DoneTimeStamp);
    if (((g_stDipRes[0].bIsInit == 0) || (g_stDipRes[0].eReport == E_DIVP_PROC_REPORT_OFF)) || (g_stDipRes[0].devinfo[2] == NULL))
    {
        seq_printf(m,"-bIsInit:%hhd- eReport:(%d) devinfo:%x\n",g_stDipRes[0].bIsInit, g_stDipRes[0].eReport,g_stDipRes[0].devinfo[2]);
    }
    else
    {
        pcVar5 = "IMMEDIATE";
        if (g_stDipRes[0].eReport == E_DIVP_PROC_REPORT_FRAMESYNC)
        {
            pcVar5 = "FRAMESYNC";
        }
        seq_printf(m,"-Report:%s- DMA:(%d)\n",pcVar5,(*(u32 *)g_stDipRes[0].devinfo[2] & 0xfff) - 1);
    }
    if (((g_stDipRes[0].bIsInit != 0) && (g_stDipRes[0].eReport != E_DIVP_PROC_REPORT_OFF)) && (g_stDipRes[0].devinfo[0] != NULL))
    {
        pcVar5 = "IMMEDIATE";
        if (g_stDipRes[0].eReport == E_DIVP_PROC_REPORT_FRAMESYNC)
        {
            pcVar5 = "FRAMESYNC";
        }
        seq_printf(m,"-Report:%s- CROP(H,V)=(%d,%d)\n",pcVar5,*(int *)g_stDipRes[0].devinfo[0] + -1, *(int *)g_stDipRes[0].devinfo[1] + -1);
    }
    seq_printf(m,"-- DivpDevInfoProcShow End ------------------------------------------------\n");
    return 0;
}

static int DivpDevInfoProcOpen(struct inode *inode, struct file *file)
{
	return single_open(file, DivpDevInfoProcShow, NULL);
}

static const struct file_operations DivpDevInfoProcOps = {
    NULL, seq_lseek, seq_read, DivpDevInfoProcWrite, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    DivpDevInfoProcOpen, NULL, single_release,
};

static int DivpShowChanInfoProcShow(struct seq_file *m, void *v)
{
    char *pcVar1;
    MHAL_DIVP_InstPrivate_t *pMVar2;
    s32 sVar3;
    s32 *psVar4;

    sVar3 = g_s32ShowChanInfoId;
    psVar4 = &g_s32ShowChanInfoId;
    if ((u32)g_s32ShowChanInfoId < 0x22)
    {
        if (g_stDipRes[0].ctx[g_s32ShowChanInfoId] != NULL)
        {
            seq_printf(m,"==============================================================\n");
            seq_printf(m,"---------- Show information channel ID: %d  ----------\n",sVar3);
            seq_printf(m,"---------------- Input Information  ----------------\n");
            seq_printf(m,"3DDI=%d, ROT=%d\n",(g_stDipRes[0].ctx[sVar3]->stAttr).eDiType, (g_stDipRes[0].ctx[sVar3]->stAttr).eRotateType);
            pMVar2 = g_stDipRes[0].ctx[sVar3];
            seq_printf(m,"DIVP Crop (X, Y, W, H) = (%d, %d, %d, %d)\n",(pMVar2->stAttr).stCropWin.u16X, (pMVar2->stAttr).stCropWin.u16Y,(pMVar2->stAttr).stCropWin.u16Width, (pMVar2->stAttr).stCropWin.u16Height);
            seq_printf(m,"Addr0=0x%x, Addr1=0x%x\n",(g_stDipRes[0].ctx[sVar3]->stDiprInfo).u32YBufAddr, (g_stDipRes[0].ctx[sVar3]->stDiprInfo).u32CBufAddr);
            seq_printf(m,"    Resolution : %d x %d\n",(g_stDipRes[0].ctx[sVar3]->stDiprInfo).u16Width, (g_stDipRes[0].ctx[sVar3]->stDiprInfo).u16Height);
            seq_printf(m,"    Stride=%d, PxlFmt=%d\n",(g_stDipRes[0].ctx[sVar3]->stDiprInfo).u16Pitch, (g_stDipRes[0].ctx[sVar3]->stDiprInfo).enDataFmt);
            seq_printf(m,"---------------- Output Information  ----------------\n");
            seq_printf(m,"Addr=0x%x\n",(g_stDipRes[0].ctx[sVar3]->stDipwInfo).u32YBufAddr);
            seq_printf(m,"    Resolution : %d x %d\n",(g_stDipRes[0].ctx[sVar3]->stDipwInfo).u16Width, (g_stDipRes[0].ctx[sVar3]->stDipwInfo).u16Height);
            seq_printf(m,"    Stride=%d, PxlFmt=%d\n",(g_stDipRes[0].ctx[sVar3]->stDipwInfo).u16Pitch, (g_stDipRes[0].ctx[sVar3]->stDipwInfo).enDataFmt);
            seq_printf(m,"==============================================================\n");
            return 0;
        }
        pcVar1 = "!!!!!!!!!! Channel %d was NOT active !!!!!!!!!!\n";
        psVar4 = NULL;
    }
    else
    {
        pcVar1 = "Please specify correct channel ID by below command: (0 ~ %d)\n  echo [ChanId] > /proc/divp/chan_info\n" ;
        sVar3 = 0x21;
    }
    seq_printf(m,pcVar1,sVar3,psVar4,m,v);
    return 0;
}

static int DivpShowChanInfoProcOpen(struct inode *inode, struct file *file)
{
	return single_open(file, DivpShowChanInfoProcShow, NULL);
}

static ssize_t DivpShowChanInfoProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    int iVar2;
    size_t p2;
    s32 local_2c;
    char buf[12];

    p2 = count;
    if (10 < count)
    {
        p2 = 0xb;
    }
    strncpy(buf,"0x00000000\n",0xc);
    if (!copy_from_user(buf, buffer, p2))
    {
        buf[p2] = 0;
        iVar2 = sscanf(buf,"%li",&local_2c);
        if (iVar2 == 1)
        {
            g_s32ShowChanInfoId = local_2c;
        }
        else
        {
            CamOsPrintf(": %s is not in hex or decimal form.\n",buf);
        }
        count = strnlen(buf,p2);
    }
    return count;
}

static const struct file_operations DivpShowChanInfoProcOps = {
    NULL, seq_lseek, seq_read, DivpShowChanInfoProcWrite, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    DivpShowChanInfoProcOpen, NULL, single_release,
};

static int DivpDumpFinalCmdProcShow(struct seq_file *m, void *v)
{
    MHAL_DIVP_InstPrivate_t *pMVar1;
    u32 uVar2;

    uVar2 = (u32)g_stDipRes[0].u8FinalChannelId;
    if (g_stDipRes[0].ctx[uVar2] == NULL)
    {
        seq_printf(m,"!!!!!!!!!! Final Command %d was NOT active !!!!!!!!!!\n",uVar2);
    }
    else
    {
        seq_printf(m,"==============================================================\n");
        seq_printf(m,"---------- Final information channel ID: %d  ----------\n",uVar2);
        seq_printf(m,"---------------- Input Information  ----------------\n");
        seq_printf(m,"3DDI=%d, ROT=%d\n",(g_stDipRes[0].ctx[uVar2]->stAttr).eDiType, (g_stDipRes[0].ctx[uVar2]->stAttr).eRotateType);
        pMVar1 = g_stDipRes[0].ctx[uVar2];
        seq_printf(m,"DIVP Crop (X, Y, W, H) = (%d, %d, %d, %d)\n",(pMVar1->stAttr).stCropWin.u16X, (pMVar1->stAttr).stCropWin.u16Y,(pMVar1->stAttr).stCropWin.u16Width, (pMVar1->stAttr).stCropWin.u16Height);
        seq_printf(m,"Addr0=0x%x, Addr1=0x%x\n",(g_stDipRes[0].ctx[uVar2]->stDiprInfo).u32YBufAddr, (g_stDipRes[0].ctx[uVar2]->stDiprInfo).u32CBufAddr);
        seq_printf(m,"    Resolution : %d x %d\n",(g_stDipRes[0].ctx[uVar2]->stDiprInfo).u16Width, (g_stDipRes[0].ctx[uVar2]->stDiprInfo).u16Height);
        seq_printf(m,"    Stride=%d, PxlFmt=%d\n",(g_stDipRes[0].ctx[uVar2]->stDiprInfo).u16Pitch, (g_stDipRes[0].ctx[uVar2]->stDiprInfo).enDataFmt);
        seq_printf(m,"---------------- Output Information  ----------------\n");
        seq_printf(m,"Addr=0x%x\n",(g_stDipRes[0].ctx[uVar2]->stDipwInfo).u32YBufAddr);
        seq_printf(m,"    Resolution : %d x %d\n",(g_stDipRes[0].ctx[uVar2]->stDipwInfo).u16Width, (g_stDipRes[0].ctx[uVar2]->stDipwInfo).u16Height);
        seq_printf(m,"    Stride=%d, PxlFmt=%d\n",(g_stDipRes[0].ctx[uVar2]->stDipwInfo).u16Pitch, (g_stDipRes[0].ctx[uVar2]->stDipwInfo).enDataFmt);
        seq_printf(m,"==============================================================\n");
    }
    return 0;
}

static int DivpDumpFinalCmdProcOpen(struct inode *inode, struct file *file)
{
	return single_open(file, DivpDumpFinalCmdProcShow, NULL);
}

static const struct file_operations DivpDumpFinalCmdProcOps = {NULL, seq_lseek, seq_read, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, DivpDumpFinalCmdProcOpen, NULL, single_release};

static int DivpDumpHvspProcShow(struct seq_file *m, void *v)
{
    seq_printf(m,"==============================================================\n");
    seq_printf(m,"HVSP TBL NAME:%s\n",pvHvspFilter);
    seq_printf(m,"HVSP TBL STATUS:%hhu\n",g_stDipRes[0].bUpdateHvsp);
    seq_printf(m,"echo [file] [exec]\n\n");
    seq_printf(m,"==============================================================\n");
    return 0;
}

static int DivpDumpHvspProcOpen(struct inode *inode, struct file *file)
{
    u32 uVar1;

    uVar1 = single_open(file,DivpDumpHvspProcShow,NULL);
    return uVar1;
}

struct file *DrvDivpFsOpenFile(char *path, int flag, int mode)
{
    struct file *filp = NULL;
    mm_segment_t oldfs;

    oldfs = get_fs();
    set_fs(KERNEL_DS);
    filp = filp_open(path, flag, mode);
    set_fs(oldfs);
    if (IS_ERR(filp))
    {
        CamOsPrintf("%s %d, Open File Fail %s err:%d\n", __FUNCTION__, 314, path, PTR_ERR(filp));
        return NULL;
    }
    return filp;
}

long unsigned int DrvDivpFsGetSize(struct file *fp)
{
    loff_t curpos, size;

    if (IS_ERR(fp))
    {
        CamOsPrintf("[%s - %d] NULL PTR_ERR_fp=%ld\n", __FUNCTION__, 327, PTR_ERR(fp));
        return 0;
    }
    curpos = vfs_llseek(fp, 0, SEEK_CUR);
    if (curpos != (long)curpos)
        return 0;
    size = vfs_llseek(fp, 0, SEEK_END);
    vfs_llseek(fp, curpos, SEEK_SET);
    if (size != (long)size)
        return 0;
    return size - curpos;
}

int DrvDivpFsReadFile(struct file *fp, char *buf, int readlen)
{
    mm_segment_t oldfs;
    loff_t pos = 0;
    int ret;

    oldfs = get_fs();
    set_fs(KERNEL_DS);
    ret = vfs_read(fp, buf, readlen, &pos);
    set_fs(oldfs);
    return ret;
}

int DrvDivpFsCloseFile(struct file *fp)
{
    filp_close(fp,0);
    return 0;
}

int DrvDivpOsStrToL(char *str, u16 u16Base, u32 *pValue)
{
    u32 uVar1;

    uVar1 = CamOsStrtol(str,0,u16Base);
    *pValue = uVar1;
    return 1;
}

int _DrvDivpOsSplit(char **arr, char *str, char *del)
{
    char *pcVar1;
    int iVar2;
    char *local_14;

    iVar2 = 0;
    local_14 = str;
    pcVar1 = strsep(&local_14,del);
    while (pcVar1 != NULL)
    {
        arr[iVar2] = pcVar1;
        iVar2 = iVar2 + 1;
        pcVar1 = strsep(&local_14,del);
    }
    return iVar2;
}

void DrvDivpOsSplitString(char *str, DrvDivpOsStringConfig_t *pstStrCfg)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = _DrvDivpOsSplit(pstStrCfg->argv, str, del);
    len = strlen(pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

static ssize_t DivpDumpHvspProcWrite(struct file *file, const char *buffer, size_t count, loff_t *pos)
{
    MS_U8 *pMVar1;
    MS_U16 MVar2;
    u32 uVar3;
    char **p0;
    unsigned long readlen;
    char **p0_00;
    struct file *fp;
    char *pcVar4;
    int iVar5;
    u32 local_40;
    u32 local_3c;
    DrvDivpOsStringConfig_t stSramStr;
    DrvDivpOsStringConfig_t stStr;

    pMVar1 = pvHvspFilter;
    if (pvHvspFilter == NULL)
    {
        pcVar4 = "[%s]Error!pvHvspFilter is NULL\n";
    }
    else
    {
        if (copy_from_user(pvHvspFilter, buffer, count))
            return count;
        p0_00 = CamOsMemAlloc(0x140);
        stStr.argv = p0_00;
        DrvDivpOsSplitString((char *)pvHvspFilter,&stStr);
        CamOsPrintf("File: %s\n",*stStr.argv);
        DrvDivpOsStrToL(stStr.argv[1],10,&local_3c);
        CamOsPrintf("exec: %d\n",local_3c);
        fp = DrvDivpFsOpenFile(*stStr.argv,0,0);
        if (fp == NULL)
        {
            CamOsPrintf("[%s]Open File Fail %s !! \n","DivpDumpHvspProcWrite",*stStr.argv);
        }
        else
        {
            p0 = CamOsMemAlloc(0xa00);
            stSramStr.argv = p0;
            readlen = DrvDivpFsGetSize(fp);
            pcVar4 = CamOsMemAlloc(readlen + 1);
            DrvDivpFsReadFile(fp,pcVar4,readlen);
            DrvDivpFsCloseFile(fp);
            pcVar4[readlen] = 0;
            DrvDivpOsSplitString(pcVar4,&stSramStr);
            CamOsPrintf("\0017[%s - %d] Cnt=%d\n","DivpDumpHvspProcWrite",0x1c6,stSramStr.argc);
            iVar5 = 0;
            do
            {
                if (*stSramStr.argv[iVar5] == 0)
                {
                    CamOsPrintf("NULL Point, %d\n",iVar5);
                }
                else
                {
                    DrvDivpOsStrToL(stSramStr.argv[iVar5],0x10,&local_40);
                    CamOsPrintf("\0017[%s - %d] Argv_%d=%s\n","DivpDumpHvspProcWrite",0x1d0,iVar5,stSramStr.argv[iVar5]);
                    MST_SRAM2_Main_DIP[iVar5] = (u8)local_40;
                    CamOsPrintf("\0017[%s - %d] SRAM2=0x%x\n","DivpDumpHvspProcWrite",0x1d3,local_40 & 0xff);
                }
                iVar5 = iVar5 + 1;
            } while (iVar5 != 0x280);
            CamOsMemRelease(pcVar4);
            CamOsMemRelease(p0);
        }
        CamOsMemRelease(p0_00);
        if (local_3c == 0)
        {
            return count;
        }
        if (g_stDipRes[0].pstCmdQInfo != NULL)
        {
            CamOsTsemDown(&gstTsem);
            if (g_stDipRes[0].bUpdateHvsp == 4)
            {
                g_stDipRes[0].bUpdateHvsp = 1;
                CamOsMsDelay(1);
            }
            g_stDipRes[0].bUpdateHvsp = 1;
            HAL_XC_HvspSramDump(g_stDipRes[0].pstCmdQInfo,E_HAL_DIPHVSP_SRAM_DUMP_HVSP,0, E_HAL_DIPHVSP_SRAM_COLOR_LUMA);
            g_stDipRes[0].bUpdateHvsp = 0;
            CamOsTsemUp(&gstTsem);
            return count;
        }
        MVar2 = HAL_XC_DIP_GetHWIdleStatus();
        if (MVar2 == 0)
        {
            g_stDipRes[0].bUpdateHvsp = 2;
            CamOsTsemDown(&gstTsem);
        }
        uVar3 = CamOsTsemTimedDown(&gstTsem,5000);
        if (uVar3 != 0xfffffffc)
        {
            g_stDipRes[0].bUpdateHvsp = 1;
            HAL_XC_HvspSramDump(NULL,E_HAL_DIPHVSP_SRAM_DUMP_HVSP,0,E_HAL_DIPHVSP_SRAM_COLOR_LUMA);
            g_stDipRes[0].bUpdateHvsp = 0;
            CamOsTsemUp(&gstTsem);
            return count;
        }
        if (g_stDipRes[0].bUpdateHvsp == 2)
        {
            CamOsTsemUp(&gstTsem);
        }
        pcVar4 = "[%s]Wait DIP Idle Fail !! \n";
        g_stDipRes[0].bUpdateHvsp = 0;
    }
    CamOsPrintf(pcVar4,"DivpDumpHvspProcWrite");
    return count;
}

static const struct file_operations DivpDumpHvspProcOps = {
    NULL, seq_lseek, seq_read, DivpDumpHvspProcWrite, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    DivpDumpHvspProcOpen, NULL, single_release,
};

void DivpProcInit(void)
{
    if (gInitDivpProc)
        return;

    CamOsPrintf("%s %d\n", __FUNCTION__, 536);
    gInitDivpProc = 1;
    if (!pvHvspFilter)
        pvHvspFilter = CamOsMemAlloc(256);

    gpRootDivpDir = proc_mkdir("divp", NULL);
    if (!gpRootDivpDir)
    {
        CamOsPrintf("[DIVP] Can not create proc\n");
        return;
    }
    if (!proc_create("dbglvl", 0444, gpRootDivpDir, &DivpDbglvlProcOps))
        goto RETURN_DBGLVL_FAIL;
    if (!proc_create("dev_info", 0444, gpRootDivpDir, &DivpDevInfoProcOps))
        goto RETURN_DEV_INFO_FAIL;
    if (!proc_create("chan_info", 0444, gpRootDivpDir, &DivpShowChanInfoProcOps))
        goto RETURN_CHAN_INFO_FAIL;
    if (!proc_create("finalcmd", 0444, gpRootDivpDir, &DivpDumpFinalCmdProcOps))
        goto RETURN_FINAL_CMD_FAIL;
    if (!proc_create("hvsp", 0444, gpRootDivpDir, &DivpDumpHvspProcOps))
        goto RETURN_HVSP_FAIL;
    return;

RETURN_HVSP_FAIL:
    remove_proc_entry("finalcmd", gpRootDivpDir);
RETURN_FINAL_CMD_FAIL:
    remove_proc_entry("chan_info", gpRootDivpDir);
RETURN_CHAN_INFO_FAIL:
    remove_proc_entry("dev_info", gpRootDivpDir);
RETURN_DEV_INFO_FAIL:
    remove_proc_entry("dbglvl", gpRootDivpDir);
RETURN_DBGLVL_FAIL:
    remove_proc_entry("hvsp", gpRootDivpDir);
}

void DivpProcDeInit(void)
{
    if (!gInitDivpProc)
        return;

    if (pvHvspFilter)
    {
        CamOsMemRelease(pvHvspFilter);
        pvHvspFilter = NULL;
    }
    CamOsPrintf("%s %d\n", __FUNCTION__, 587);
    gInitDivpProc = 0;
    remove_proc_entry("hvsp", gpRootDivpDir);
    remove_proc_entry("dbglvl", gpRootDivpDir);
    remove_proc_entry("dev_info", gpRootDivpDir);
    remove_proc_entry("chan_info", gpRootDivpDir);
    remove_proc_entry("finalcmd", gpRootDivpDir);
    remove_proc_entry("divp", NULL);
}

