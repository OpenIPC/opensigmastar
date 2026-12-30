#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include "../../inc/linux/drv_scl_os.h"
#include "../../inc/scl_dbg.h"
#include "../../inc/drv_scl_debug.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../../../hal/common/inc/hal_scl_enum.h"

#define SCL_SYSFS_ARGV_SIZE   (sizeof(unsigned char *) * 320)
#define SCL_SYSFS_SRAM_SIZE   320

#define SCL_ERR(_fmt, _args...) CamOsPrintf(KERN_WARNING "\033[1;31m" _fmt "\033[m", ##_args)

void DrvSclIrqResetSclHistInts(void);
void DrvSclIrqPrintSclHistInts(HalSclIrqEnableType_e enIsrType, unsigned char u8Flag);

static ssize_t check_ptgen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_ptgen_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_proc_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_proc_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_m2m_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_m2m_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_hvsp_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_hvsp_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_reg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_reg_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvSclSysfsInit(void *device);

static long unsigned int gu32RegAddr = 0x1210;

static short unsigned int gu16RegVal;

static short unsigned int gu16RegMsk = 0xFFFF;

static short unsigned int gu16RegOffset;

static unsigned char gbAllBank = 1;

static ssize_t check_ptgen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    size_t sVar1;

    sVar1 = 0;
    if (buf != NULL)
    {
        DrvSclDebugSetPatgenEx(buf);
        sVar1 = n;
    }
    return sVar1;
}

static DEVICE_ATTR(reg, 0644, check_reg_show, check_reg_store);

static ssize_t check_ptgen_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t sVar1;

    sVar1 = CamOsSnprintf(buf,0x1000, "0:close\n1:all static\n2:all dynamic\n3:inst static\n4:inst dynamic\n5:all dynamic by sclself\n6:inst dynamic by sclself\n" );
    return sVar1;
}

static DEVICE_ATTR(ptgen, 0644, check_ptgen_show, check_ptgen_store);

static ssize_t check_proc_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char **pVirAddr;
    unsigned long local_1c;
    DrvSclOsStringConfig_t stStrCfg;

    if (buf == NULL)
    {
        n = 0;
    }
    else
    {
        local_1c = 0;
        stStrCfg.argc = (int)buf;
        stStrCfg.argv = (char **)n;
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        DrvSclOsStrToL(*stStrCfg.argv,10,&local_1c);
        DrvSclDebugSetDbgInst((u8)local_1c);
        DrvSclOsMemFree(pVirAddr);
    }
    return n;
}

static ssize_t check_proc_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    unsigned long uVar1;

    uVar1 = DrvSclDebugProcShow(buf);
    return uVar1;
}

static DEVICE_ATTR(proc, 0644, check_proc_show, check_proc_store);

static ssize_t check_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char **pVirAddr;
    unsigned long local_24;
    DrvSclOsStringConfig_t stStrCfg;

    if (buf == NULL)
    {
        n = 0;
    }
    else
    {
        local_24 = 0;
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        DrvSclDebugSetDbgIrqType(0);
        DrvSclOsStrToL(*stStrCfg.argv,0x10,&local_24);
        if (local_24 == 0)
        {
            DrvSclIrqResetSclHistInts();
        }
        else
        {
            DrvSclIrqPrintSclHistInts(E_HAL_SCL_IRQ_RT,(u8)local_24);
        }
        DrvSclOsMemFree(pVirAddr);
    }
    return n;
}

static ssize_t check_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    unsigned long uVar1;

    uVar1 = DrvSclDebugStatisticShow(buf);
    return uVar1;
}

static DEVICE_ATTR(ints, 0644, check_ints_show, check_ints_store);

static ssize_t check_m2m_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char **pVirAddr;
    unsigned long local_1c;
    DrvSclOsStringConfig_t stStrCfg;

    if (buf == NULL)
    {
        n = 0;
    }
    else
    {
        local_1c = 0;
        stStrCfg.argc = (int)buf;
        stStrCfg.argv = (char **)n;
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        DrvSclDebugSetDbgIrqType(1);
        DrvSclOsStrToL(*stStrCfg.argv,0x10,&local_1c);
        if (local_1c == 0)
        {
            DrvSclIrqResetSclHistInts();
        }
        else
        {
            DrvSclIrqPrintSclHistInts(E_HAL_SCL_IRQ_M2M,(u8)local_1c);
        }
        DrvSclOsMemFree(pVirAddr);
    }
    return n;
}

static ssize_t check_m2m_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    unsigned long uVar1;

    uVar1 = DrvSclDebugStatisticShow(buf);
    return uVar1;
}

static DEVICE_ATTR(m2m_ints, 0644, check_m2m_ints_show, check_m2m_ints_store);

static ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char **pVirAddr;
    char *ps8DbgType;
    unsigned long local_1c;
    DrvSclOsStringConfig_t stStrCfg;

    if (buf == NULL)
    {
        n = 0;
    }
    else
    {
        local_1c = 0;
        stStrCfg.argc = (int)buf;
        stStrCfg.argv = (char **)n;
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        ps8DbgType = *stStrCfg.argv;
        DrvSclOsStrToL(stStrCfg.argv[1],0x10,&local_1c);
        DrvSclDebugSetMsgDbgLevel(ps8DbgType,local_1c);
        DrvSclOsMemFree(pVirAddr);
    }
    return n;
}

static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    unsigned long uVar1;

    uVar1 = DrvSclDebugGetMsgDbgLevel(buf);
    return uVar1;
}

static DEVICE_ATTR(dbgmg, 0644, check_dbgmg_show, check_dbgmg_store);

static ssize_t check_hvsp_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char **pVirAddr;
    char **pVirAddr_00;
    struct file *pfVar1;
    unsigned long uVar2;
    int iVar3;
    char *pcVar4;
    u8 *pHvspId;
    u8 bVar5;
    int iVar6;
    u8 *pHvspMod;
    char *pcVar7;
    unsigned long local_3c;
    DrvSclOsStringConfig_t stStrCfg;
    DrvSclOsStringConfig_t stSramStr;

    if (buf == NULL)
    {
        n = 0;
    }
    else
    {
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        if (stStrCfg.argc < 4)
        {
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] echo [hvspId] [up/down] [file_path_v] [file_path_h]\n\x1b[m" ,"DRV_SCL_SYSFS","check_hvsp_store",0x158);
            DrvSclOsMemFree(pVirAddr);
            n = 0;
        }
        else
        {
            iVar6 = 0;
            local_3c = 0;
            pVirAddr_00 = DrvSclOsMemalloc(0x500,0);
            pcVar7 = stStrCfg.argv[2];
            pHvspId = (u8 *)*stStrCfg.argv;
            pHvspMod = (u8 *)stStrCfg.argv[1];
            stSramStr.argv = pVirAddr_00;
            pfVar1 = DrvSclFsOpenFile(pcVar7,0,0);
            if (pfVar1 == NULL)
            {
                CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Open File Fail [%s]\n\x1b[m","DRV_SCL_SYSFS", "check_hvsp_store",0x123,pcVar7);
            }
            else
            {
                uVar2 = DrvSclFsGetSize(pfVar1);
                pcVar7 = DrvSclOsMemalloc(uVar2,0);
                DrvSclFsReadFile(pfVar1,pcVar7,uVar2);
                DrvSclFsCloseFile(pfVar1);
                pcVar7[uVar2 - 1] = 0;
                DrvSclOsSplitString(pcVar7,&stSramStr);
                CamOsPrintf("\0017[%s @ %d] VTable entry cnt [%d]\n","check_hvsp_store",0x106,stSramStr.argc );
                do
                {
                    iVar3 = DrvSclOsStrcmp(stSramStr.argv[iVar6],"");
                    if (iVar3 == 0)
                    {
                        CamOsPrintf("\0017NULL pointer at [%d]\n",iVar6);
                    }
                    else
                    {
                        DrvSclOsStrToL(stSramStr.argv[iVar6],0x10,&local_3c);
                        CamOsPrintf("\0017[%s @ %d] Arg_%d [%s]\n","check_hvsp_store",0x111,iVar6, stSramStr.argv[iVar6]);
                        iVar3 = DrvSclOsStrcmp((char *)pHvspMod,"up");
                        if (iVar3 == 0)
                        {
                            pcVar4 = "\0017[%s @ %d] SRAM1 [0x%x]\n";
                            bVar5 = (u8)local_3c;
                            MST_SRAM1_Main[0][iVar6] = bVar5;
                            iVar3 = 0x116;
                        }
                        else
                        {
                            iVar3 = DrvSclOsStrcmp((char *)pHvspMod,"down");
                            if (iVar3 != 0) goto LAB_000198cc;
                            pcVar4 = "\0017[%s @ %d] SRAM2 [0x%x]\n";
                            bVar5 = (u8)local_3c;
                            MST_SRAM2_Main[0][iVar6] = bVar5;
                            iVar3 = 0x11b;
                        }
                        CamOsPrintf(pcVar4,"check_hvsp_store",iVar3,(u32)bVar5);
                    }
LAB_000198cc:
                    iVar6++;
                } while (iVar6 != 0x140);
                DrvSclOsMemFree(pcVar7);
            }
            pcVar7 = stStrCfg.argv[3];
            pfVar1 = DrvSclFsOpenFile(pcVar7,0,0);
            if (pfVar1 == NULL)
            {
                CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Open File Fail [%s]\n\x1b[m","DRV_SCL_SYSFS", "check_hvsp_store",0x14f,pcVar7);
            }
            else
            {
                uVar2 = DrvSclFsGetSize(pfVar1);
                pcVar7 = DrvSclOsMemalloc(uVar2,0);
                DrvSclFsReadFile(pfVar1,pcVar7,uVar2);
                DrvSclFsCloseFile(pfVar1);
                iVar6 = 0;
                pcVar7[uVar2 - 1] = 0;
                DrvSclOsSplitString(pcVar7,&stSramStr);
                CamOsPrintf("\0017[%s @ %d] HTable entry cnt [%d]\n","check_hvsp_store",0x132,stSramStr.argc );
                do
                {
                    iVar3 = DrvSclOsStrcmp(stSramStr.argv[iVar6],"");
                    if (iVar3 == 0)
                    {
                        CamOsPrintf("\0017NULL pointer at [%d]\n",iVar6);
                    }
                    else
                    {
                        DrvSclOsStrToL(stSramStr.argv[iVar6],0x10,&local_3c);
                        CamOsPrintf("\0017[%s @ %d] Arg_%d [%s]\n","check_hvsp_store",0x13d,iVar6, stSramStr.argv[iVar6]);
                        iVar3 = DrvSclOsStrcmp((char *)pHvspMod,"up");
                        if (iVar3 == 0)
                        {
                            pcVar4 = "\0017[%s @ %d] SRAM1 [0x%x]\n";
                            bVar5 = (u8)local_3c;
                            MST_SRAM1_Main[1][iVar6] = bVar5;
                            iVar3 = 0x142;
                        }
                        else
                        {
                            iVar3 = DrvSclOsStrcmp((char *)pHvspMod,"down");
                            if (iVar3 != 0) goto LAB_000199b8;
                            pcVar4 = "\0017[%s @ %d] SRAM2 [0x%x]\n";
                            bVar5 = (u8)local_3c;
                            MST_SRAM2_Main[1][iVar6] = bVar5;
                            iVar3 = 0x147;
                        }
                        CamOsPrintf(pcVar4,"check_hvsp_store",iVar3,(u32)bVar5);
                    }
LAB_000199b8:
                    iVar6++;
                } while (iVar6 != 0x140);
                DrvSclOsMemFree(pcVar7);
            }
            DrvSclDebugDumpHvspSramData(pHvspMod,pHvspId);
            DrvSclOsMemFree(pVirAddr_00);
            DrvSclOsMemFree(pVirAddr);
        }
    }
    return n;
}

static ssize_t check_hvsp_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t sVar1;

    sVar1 = CamOsSnprintf(buf,0x1000,"echo [hvspId] [up/down] [file_path_v] [file_path_h]\n");
    return sVar1;
}

static DEVICE_ATTR(hvsp, 0644, check_hvsp_show, check_hvsp_store);

static ssize_t check_reg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    static unsigned long u32Inst = 0xff;
    char **pVirAddr;
    int iVar1;
    unsigned long local_3c;
    unsigned long local_38;
    unsigned long local_34;
    unsigned long local_30;
    DrvSclOsStringConfig_t stStrCfg;
    DrvSclDebugCmdReg_t stDbgCmdRegCfg;

    if (buf != NULL)
    {
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        local_3c = 0;
        local_38 = 0;
        local_34 = 0;
        local_30 = 0;
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        iVar1 = DrvSclOsStrcmp(*stStrCfg.argv,"a");
        if (iVar1 == 0)
            DrvSclOsStrToL(stStrCfg.argv[1],0x10,&local_3c);
        iVar1 = DrvSclOsStrcmp(stStrCfg.argv[2],"o");
        if (iVar1 == 0)
            DrvSclOsStrToL(stStrCfg.argv[3],0x10,&local_38);
        iVar1 = DrvSclOsStrcmp(stStrCfg.argv[4],"v");
        if (iVar1 == 0)
            DrvSclOsStrToL(stStrCfg.argv[5],0x10,&local_34);
        iVar1 = DrvSclOsStrcmp(stStrCfg.argv[6],"m");
        if (iVar1 == 0)
            DrvSclOsStrToL(stStrCfg.argv[7],0x10,&local_30);
        iVar1 = DrvSclOsStrcmp(stStrCfg.argv[8],"all");
        gbAllBank = iVar1 == 0;
        iVar1 = DrvSclOsStrcmp(stStrCfg.argv[9],"inst");
        if (iVar1 == 0)
            DrvSclOsStrToL(stStrCfg.argv[10],10,&u32Inst);
        gu16RegVal = local_34;
        gu16RegOffset = local_38;
        gu16RegMsk = local_30;
        stDbgCmdRegCfg.u16Data = local_34;
        gu32RegAddr = local_3c;
        stDbgCmdRegCfg.u32Addr = (local_38 & 0xffff) << 1 | local_3c << 8;
        stDbgCmdRegCfg.u16Mask = gu16RegMsk;
        stDbgCmdRegCfg.u8Inst = (gbAllBank == 0) ? u32Inst : 0xff;
        DrvSclDebugSetReg(&stDbgCmdRegCfg);
        CamOsPrintf("\0017[%s] Write inst [%lx] OK\n", __FUNCTION__, u32Inst);
        DrvSclOsMemFree(pVirAddr);
    }
    else
        n = 0;
    return n;
}

static ssize_t check_reg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 u32RegAddr;
    unsigned long uVar1;

    u32RegAddr = gu32RegAddr << 8 | (u32)gu16RegOffset << 1;
    if (u32RegAddr != 0)
    {
        uVar1 = DrvSclDebugRegShow(u32RegAddr,&gu16RegVal,gbAllBank);
        return uVar1;
    }
    return 0;
}

static ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char **pVirAddr;
    unsigned long local_24;
    DrvSclOsStringConfig_t stStrCfg;

    if (buf == NULL)
    {
        n = 0;
    }
    else
    {
        local_24 = 0;
        pVirAddr = DrvSclOsMemalloc(0x500,0);
        stStrCfg.argv = pVirAddr;
        DrvSclOsSplitString(buf,&stStrCfg);
        DrvSclOsStrToL(*stStrCfg.argv,10,&local_24);
        DrvSclDebugShowAllFclk1Clock();
        CamOsPrintf("\0017[%s] Set clock [%ld]\n",__FUNCTION__,local_24);
        if (local_24 == 0)
        {
            DrvSclOsCloseFclk1(NULL);
        }
        else
        {
            DrvSclOsSetFclk1(NULL,local_24);
            DrvSclModulePreSetClkRate(local_24);
        }
        DrvSclOsMemFree(pVirAddr);
    }
    return n;
}

static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    unsigned long uVar1;
    ssize_t sVar2;

    uVar1 = DrvSclModuleGetClk();
    sVar2 = CamOsSnprintf(buf,0x1000,"%lu\n",uVar1);
    return sVar2;
}

static DEVICE_ATTR(clk, 0644, check_clk_show, check_clk_store);

void DrvSclSysfsInit(void *device)
{
    DrvSclDebugInit();
    CamDeviceCreateFile(device,&dev_attr_ptgen);
    CamDeviceCreateFile(device,&dev_attr_proc);
    CamDeviceCreateFile(device,&dev_attr_ints);
    CamDeviceCreateFile(device,&dev_attr_m2m_ints);
    CamDeviceCreateFile(device,&dev_attr_dbgmg);
    CamDeviceCreateFile(device,&dev_attr_hvsp);
    CamDeviceCreateFile(device,&dev_attr_reg);
    CamDeviceCreateFile(device,&dev_attr_clk);
}
