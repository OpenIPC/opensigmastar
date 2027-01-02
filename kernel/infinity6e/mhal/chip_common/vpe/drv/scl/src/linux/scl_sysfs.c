#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include "../../../../hal/common/inc/hal_scl_common_all.h"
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
static ssize_t check_func_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_func_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_reg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_reg_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvSclSysfsInit(void *device);

static long unsigned int gu32RegAddr = 0x1210;

static short unsigned int gu16RegVal;

static short unsigned int gu16RegMsk;

static short unsigned int gu16RegOffset;

static unsigned char gbAllBank = 1;

static ssize_t check_ptgen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvSclDebugSetPatgenEx((const unsigned char *)buf);
        return n;
    }
    return 0;
}

static DEVICE_ATTR(reg, 0644, check_reg_show, check_reg_store);

static ssize_t check_ptgen_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE,
                         "0:close\n1:all static\n2:all dynamic\n3:inst static\n4:inst dynamic\n5:all dynamic by sclself\n6:inst dynamic by sclself\n");
}

static DEVICE_ATTR(ptgen, 0644, check_ptgen_show, check_ptgen_store);

static ssize_t check_proc_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           u32Inst = 0;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = (char **)ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        DrvSclOsStrToL(stStrCfg.argv[0], 10, (unsigned long *)&u32Inst);

        DrvSclDebugSetDbgInst(u32Inst);

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_proc_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugProcShow((unsigned char *)buf);
}

static DEVICE_ATTR(proc, 0644, check_proc_show, check_proc_store);

static ssize_t check_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvSclOsStringConfig_t stStrCfg;
        unsigned long          u32Flag = 0;
        char **                ppArgv;

        ppArgv        = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);
        stStrCfg.argv = (char **)ppArgv;
        DrvSclOsSplitString((char *)buf, &stStrCfg);
        DrvSclDebugSetDbgIrqType(0);
        DrvSclOsStrToL(stStrCfg.argv[0], 16, &u32Flag);
        if (u32Flag)
        {
            DrvSclIrqPrintSclHistInts(E_HAL_SCL_IRQ_RT, (unsigned char)u32Flag);
        }
        else
        {
            DrvSclIrqResetSclHistInts();
        }
        DrvSclOsMemFree(ppArgv);
        return n;
    }

    return 0;
}

static ssize_t check_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(ints, 0644, check_ints_show, check_ints_store);

static ssize_t check_m2m_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvSclOsStringConfig_t stStrCfg;
        unsigned long          u32Flag = 0;
        char **                ppArgv;

        ppArgv        = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);
        stStrCfg.argv = (char **)ppArgv;
        DrvSclOsSplitString((char *)buf, &stStrCfg);
        DrvSclDebugSetDbgIrqType(1);
        DrvSclOsStrToL(stStrCfg.argv[0], 16, &u32Flag);
        if (u32Flag)
        {
            DrvSclIrqPrintSclHistInts(E_HAL_SCL_IRQ_M2M, (unsigned char)u32Flag);
        }
        else
        {
            DrvSclIrqResetSclHistInts();
        }
        DrvSclOsMemFree(ppArgv);
        return n;
    }

    return 0;
}

static ssize_t check_m2m_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(m2m_ints, 0644, check_m2m_ints_show, check_m2m_ints_store);

static ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           u32level = 0;
        unsigned char *        ps8DbgType;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = (char **)ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        ps8DbgType = stStrCfg.argv[0];
        DrvSclOsStrToL(stStrCfg.argv[1], 16, (unsigned long *)&u32level);

        DrvSclDebugSetMsgDbgLevel(ps8DbgType, u32level);

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugGetMsgDbgLevel((unsigned char *)buf);
}

static DEVICE_ATTR(dbgmg, 0644, check_dbgmg_show, check_dbgmg_store);

static ssize_t check_hvsp_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL == buf)
        return 0;
    DrvSclOsStringConfig_t stStrCfg;
    char **                ppArgv;
    ppArgv        = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);
    stStrCfg.argv = (char **)ppArgv;
    DrvSclOsSplitString((char *)buf, &stStrCfg);
    if (stStrCfg.argc >= 4)
    {
        DrvSclOsStringConfig_t stSramStr;
        struct file *          pstReadFile;
        unsigned long          u32Value = 0;
        unsigned long          u32FileSize;
        int                    i;
        char *                 pBuf;
        char *                 pHvspId;
        char *                 pHvspMod;
        char *                 pFileName;
        char **                ppSramArgv;
        ppSramArgv     = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);
        pHvspId        = stStrCfg.argv[0];
        pHvspMod       = stStrCfg.argv[1];
        stSramStr.argv = ppSramArgv;
        pFileName   = stStrCfg.argv[2];
        pstReadFile = DrvSclFsOpenFile(pFileName, O_RDONLY, 0);
        if (pstReadFile)
        {
            u32FileSize = DrvSclFsGetSize(pstReadFile);
            pBuf        = DrvSclOsMemalloc(u32FileSize, 0);
            DrvSclFsReadFile(pstReadFile, pBuf, u32FileSize);
            DrvSclFsCloseFile(pstReadFile);
            pBuf[u32FileSize - 1] = '\0';
            DrvSclOsSplitString(pBuf, &stSramStr);
            CamOsPrintf(KERN_DEBUG "[%s @ %d] VTable entry cnt [%d]\n", __FUNCTION__, 262, stSramStr.argc);
            for (i = 0; i < SCL_SYSFS_SRAM_SIZE; i++)
            {
                if (DrvSclOsStrcmp(stSramStr.argv[i], "") == 0)
                {
                    CamOsPrintf(KERN_DEBUG "NULL pointer at [%d]\n", i);
                }
                else
                {
                    DrvSclOsStrToL(stSramStr.argv[i], 16, &u32Value);
                    CamOsPrintf(KERN_DEBUG "[%s @ %d] Arg_%d [%s]\n", __FUNCTION__, 273, i, stSramStr.argv[i]);
                    if (DrvSclOsStrcmp(pHvspMod, "up") == 0)
                    {
                        MST_SRAM1_Main[0][i] = (unsigned char)u32Value;
                        CamOsPrintf(KERN_DEBUG "[%s @ %d] SRAM1 [0x%x]\n", __FUNCTION__, 278, (unsigned char)u32Value);
                    }
                    else if (DrvSclOsStrcmp(pHvspMod, "down") == 0)
                    {
                        MST_SRAM2_Main[0][i] = (unsigned char)u32Value;
                        CamOsPrintf(KERN_DEBUG "[%s @ %d] SRAM2 [0x%x]\n", __FUNCTION__, 283, (unsigned char)u32Value);
                    }
                }
            }
            DrvSclOsMemFree(pBuf);
        }
        else
            SCL_ERR("[%s] [%s @ %d] Open File Fail [%s]\n", "DRV_SCL_SYSFS", __FUNCTION__, 291, pFileName);
        pFileName   = stStrCfg.argv[3];
        pstReadFile = DrvSclFsOpenFile(pFileName, O_RDONLY, 0);
        if (pstReadFile)
        {
            u32FileSize = DrvSclFsGetSize(pstReadFile);
            pBuf        = DrvSclOsMemalloc(u32FileSize, 0);
            DrvSclFsReadFile(pstReadFile, pBuf, u32FileSize);
            DrvSclFsCloseFile(pstReadFile);
            pBuf[u32FileSize - 1] = '\0';
            DrvSclOsSplitString(pBuf, &stSramStr);
            CamOsPrintf(KERN_DEBUG "[%s @ %d] HTable entry cnt [%d]\n", __FUNCTION__, 306, stSramStr.argc);
            for (i = 0; i < SCL_SYSFS_SRAM_SIZE; i++)
            {
                if (DrvSclOsStrcmp(stSramStr.argv[i], "") == 0)
                {
                    CamOsPrintf(KERN_DEBUG "NULL pointer at [%d]\n", i);
                }
                else
                {
                    DrvSclOsStrToL(stSramStr.argv[i], 16, &u32Value);
                    CamOsPrintf(KERN_DEBUG "[%s @ %d] Arg_%d [%s]\n", __FUNCTION__, 317, i, stSramStr.argv[i]);
                    if (DrvSclOsStrcmp(pHvspMod, "up") == 0)
                    {
                        MST_SRAM1_Main[1][i] = (unsigned char)u32Value;
                        CamOsPrintf(KERN_DEBUG "[%s @ %d] SRAM1 [0x%x]\n", __FUNCTION__, 322, (unsigned char)u32Value);
                    }
                    else if (DrvSclOsStrcmp(pHvspMod, "down") == 0)
                    {
                        MST_SRAM2_Main[1][i] = (unsigned char)u32Value;
                        CamOsPrintf(KERN_DEBUG "[%s @ %d] SRAM2 [0x%x]\n", __FUNCTION__, 327, (unsigned char)u32Value);
                    }
                }
            }
            DrvSclOsMemFree(pBuf);
        }
        else
            SCL_ERR("[%s] [%s @ %d] Open File Fail [%s]\n", "DRV_SCL_SYSFS", __FUNCTION__, 335, pFileName);
        DrvSclDebugDumpHvspSramData(pHvspMod, pHvspId);
        DrvSclOsMemFree(ppSramArgv);
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] echo [hvspId] [up/down] [file_path_v] [file_path_h]\n", "DRV_SCL_SYSFS", __FUNCTION__, 344);
        DrvSclOsMemFree(ppArgv);
        return 0;
    }
    DrvSclOsMemFree(ppArgv);
    return n;
}

static ssize_t check_hvsp_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE, "echo [hvspId] [up/down] [file_path_v] [file_path_h]\n");
}

static DEVICE_ATTR(hvsp, 0644, check_hvsp_show, check_hvsp_store);

static ssize_t check_func_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           bEnable = 0;
        unsigned char *        ps8FuncType;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = (char **)ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        ps8FuncType = stStrCfg.argv[0];
        DrvSclOsStrToL(stStrCfg.argv[1], 10, (unsigned long *)&bEnable);

        DrvSclDebugFuncEnable(ps8FuncType, bEnable);

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_func_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugFuncShow((unsigned char *)buf);
}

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
        stDbgCmdRegCfg.u16Data = local_34;
        gu32RegAddr = local_3c;
        stDbgCmdRegCfg.u32Addr = (local_38 & 0xffff) << 1 | local_3c << 8;
        stDbgCmdRegCfg.u16Mask = local_30;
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

    u32RegAddr = gu16RegOffset << 1 | gu32RegAddr << 8;
    if (u32RegAddr != 0)
        return DrvSclDebugRegShow(u32RegAddr,&gu16RegVal,gbAllBank);
    return 0;
}

static DEVICE_ATTR(func, 0644, check_func_show, check_func_store);

static ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           u32ClkRate = 0;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = (char **)ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        DrvSclOsStrToL(stStrCfg.argv[0], 10, (unsigned long *)&u32ClkRate);

        DrvSclDebugShowAllFclk1Clock();

        CamOsPrintf(KERN_DEBUG "[%s] Set clock [%ld]\n", __FUNCTION__, u32ClkRate);

        if (u32ClkRate)
        {
            DrvSclOsSetFclk1(NULL, u32ClkRate);
            DrvSclModulePreSetClkRate(u32ClkRate);
        }
        else
        {
            DrvSclOsCloseFclk1(NULL);
        }

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE, "%lu\n", DrvSclModuleGetClk());
}

static DEVICE_ATTR(clk, 0644, check_clk_show, check_clk_store);

void DrvSclSysfsInit(void *device)
{
    DrvSclDebugInit();
    CamDeviceCreateFile(device, &dev_attr_ptgen);
    CamDeviceCreateFile(device, &dev_attr_proc);
    CamDeviceCreateFile(device, &dev_attr_ints);
    CamDeviceCreateFile(device, &dev_attr_m2m_ints);
    CamDeviceCreateFile(device, &dev_attr_dbgmg);
    CamDeviceCreateFile(device, &dev_attr_hvsp);
    CamDeviceCreateFile(device, &dev_attr_func);
    CamDeviceCreateFile(device, &dev_attr_reg);
    CamDeviceCreateFile(device, &dev_attr_clk);
}
